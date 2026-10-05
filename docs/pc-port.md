# The native PC build (M6)

How to build and test the PC side, what `build/pc/` holds, and the rules of the data-symbol model and the address
translation. The design and its reasons are in `docs/PLAN.md` §2.7; this file is the working description of what
exists. Nothing here runs a game function yet (M7); the M6 task 2 skeleton proves the build plumbing, the data-symbol
model and the translation, task 3 adds the ordering-table layer (libgpu macros, the walker, the Psy-Q OT functions), and
task 5 (round 1 of 3) the software GPU's untextured core.

## Build and test

```
make            # first: the PC build reads the matching build's unit settings and symbol table
make tools      # first time: also unpacks the pinned SDL3 source to bin/sdl3-src (tools/tools.lock, `sdl3-src`)
make pc         # configure_pc.py -> build/pc/build.ninja, then `nice -n 19 ninja -j3` (SDL3 first time: minutes)
make pc-test    # make pc, then build/pc/pc_selftest, pc_gputest, pc_gpusoft, pc_gtetest and pc_cdtest (one summary line each: `pc-selftest: PASS (N checks; ...)`,
                # `pc-gputest: PASS (N checks; ...)`, `pc-gpusoft: PASS (N checks)` after a `pc-gpusoft: scene VRAM hash 0x...` line, `pc-gtetest: ...`,
                # `pc-cdtest: PASS (N checks; ...)`; exit 0/1); since task 10 also `pc_xatest`, `pc_xaplay --dummy`, `pc_padtest` and `pc_padinput` ("Clock and pad"), and since task 11 `pc_datatest` (`pc-datatest: PASS (N checks)`; "The C walk"), since M7 `pc_threadtest` (`pc-threadtest: PASS (N checks; ...)`; "Kernel and events") and `pc_libgtetest` (`pc-libgtetest: PASS (N checks)`; "libgte set-up and libsys") and `pc_sndtest` (`pc-sndtest: PASS (N checks)`; "libsnd/libspu stubs") and `pc_videotest` (`pc-videotest: PASS (N checks; ...)`; "Video") and `pc_functest` (`pc-functest: PASS (N checks, M function(s))`; "FUNCTIONAL equivalence tests")
make pc-game DUMP="300 600"  # also writes the display area at those vblanks as build/pc/frames/vblank<N>.png ("Video"); `pc_game --window` (by hand) opens the SDL3 window
make pc-cd      # M6 exit test 3 (needs make extract and make): ROCK_NEO.EXE through the CD HLE ("CD layer"); last line `pc-cd: PASS (...)`
make pc-data    # M6 exit test 6 (needs make extract and make): archives read from the disc image, chunks loaded into ps1ram, C walks equal datawalk.py ("The C walk"); last line `pc-data: PASS (...)`
make pc-libsnd  # needs build/pc/libsnd/libsnd.json (tools/pc/redux_libsnd.py, make redux): the libsnd/libspu stubs against the original's recorded returns ("libsnd/libspu stubs"); last line `pc-libsnd: PASS (...)`
make pc-gtelib  # needs make extract and make: rsin/rcos with ROCK_NEO.EXE's text in ps1ram against a reference read from the extracted EXE's table ("libgte set-up and libsys"); last line `pc-gtelib: PASS (...)`
make pc-san     # the same build with ASan+UBSan in build/pc-san/ (`configure_pc.py --sanitize`; "Sanitizers"; SDL3 shared with build/pc)
make pc-san-test # make pc-san, then tools/pc/san_test.py: negative controls, every make pc-test program, the GTE replay, pc-cd/pc-xa/pc-data on the sanitized programs; last line `pc-san: PASS (...)`
make pc-check   # the separate host-compile + lint check of the game sources (docs/PLAN.md §2.7)
```

None of `pc`, `pc-test`, `pc-san`, `pc-san-test` or the SDL3 build runs from `make`, `make check`, `make tools` or the default
`tools/ci_local.sh` (`make tools` only downloads and unpacks the source tarball). **Reproducibility run:** `tools/ci_local.sh --pc`
(opt-in; the default stays the matching build's proof) adds, in the fresh worktree after `make hygiene` and before the clean-tree
step: `make pc-check`, `make pc-test`, `make pc-san-test`, `make pc-cd`, `make pc-xa`, `make pc-data`, `make pc-gtelib`. They need nothing the
worktree does not have: SDL3's source comes from `make tools`, the four disc-image checks use the worktree's own `make extract` and the
image `make check` rebuilt, and no PC step writes outside `build/` (the clean-tree step proves it). `make pc-gte`, `make pc-vram` and the
libgpu/libcd/otmap probes are left out: they need `make redux` (30-60 min of build). The cost is the first SDL3 build (minutes, 3 jobs). Parallelism is capped at 3 jobs under `nice -n 19` on
purpose: a big parallel build once froze this machine. `ninja -f build/pc/build.ninja libs` builds the archives and the
symbol file without SDL3 (and without a self-test program). `rm -rf build/pc` starts over (SDL3 included: rebuilding it
is slow, so remove `build/pc/obj` and the archives instead to keep it).

Tests that need neither SDL3 nor a built tree: `tests/test_gen_syms.py`, `tests/test_configure_pc.py`,
`tests/test_pc_runtime.py`, `tests/test_pc_gpu.py`, `tests/test_pc_gpusoft.py`, `tests/test_cd_check.py`, `tests/test_san_test.py` and `tests/test_data_check.py` (the last compares the C walks with the Python on synthetic archives and needs `pc_datatest`/`pc_datacheck` built, else skips those; host gcc only; the last two build the GPU
test and the software-GPU test from the sources, also under ASan/UBSan; `test_pc_gpu.py` checks the macro bodies as
preprocessed text).

## M6 exit review

The eight exit tests of M6 (`.team/m6-design-r3-report.md` §F.4, `docs/PLAN.md` M6 row), run on `429e228` on 2026-10-02 (M6 task 13). **All eight pass.** M6 is not closed:
it closes at gate D4′ (the user's decision) after the user's two checks (the human listen and the real controller, below). Wall times are for a warm tree
(SDL3 and the PC objects already built); every command ran under `nice -n 10`. Facts that live elsewhere in this file are linked, not repeated.

| # | Criterion (§F.4) | Command, last line, exit, time | What it proves | What it leaves open |
|---|---|---|---|---|
| 1 | A TIM-textured polygon from an ordering table built with the PC libgpu macros, drawn through `gpu_classic` → `gpu_soft`; VRAM equals a Redux reference | `make pc-test` (the `pc_gpusoft` run): `pc-gpusoft: PASS (5061 checks)`, hash `0x4dd49c95`, 0, 6 s. `make pc-vram`: `pc-vram: 98 scenes, 44 match, 54 acknowledged, 0 unexpected (Redux 6a5223a1 -interpreter -softgpu)`, 0, 59 s | The exit scene (`test_tim_scene`, "Software GPU"): a `POLY_FT4` from `setPolyFT4`/`setXY4`/`setUV4`/`getTPage`/`getClut`, a `TILE` and a `DR_MODE` linked with `addPrim` into a `ClearOTagR` table, `DrawOTag`, every pixel of the 80 × 64 area hand-derived; run once with table, primitives and TIM in `ps1ram` and once in `PRIM_BUF` buffers: equal VRAM hashes. Redux replays the same GP0/GP1 words and `ot-scene` and `tim-scene` are both `MATCH` | The TIM is synthetic (built in the test), not a disc texture. Redux is fed the **GP0 word stream through its ports**, not the linked list: it proves the rasterizer, not the OT walk (that is the hand-derived pixels and `pc_gputest`; the original `DrawOTag`/DMA is measured separately, "libgpu HLE"). 54 of 98 scenes are ACK, not MATCH: **35** because Redux contradicts a stated psx-spx rule (R1, R2, R3, R5, R7, R8, R11, R12, R13: fill and transfer wrap and size masks, mask on transfers, line and textured dither, line end pixels, rectangle flips; `config/pc_vram_acknowledged.yaml` gives each psx-spx statement) and **19** (R9, two with R10) because the copied 16.16 gradient fit is inexact: one 5-bit step or one texel off at ties, 2,543 pixels in all, **a deviation of ours with no psx-spx reason** (psx-spx gives no algorithm; the rule is copied from Redux where psx-spx is silent: "What was applied"). Neither renderer is hardware |
| 2 | GTE results equal PCSX-Redux vectors | `make pc-gte`: `pc-gte: 60001 vectors, 58201 match, 1800 acknowledged, 0 unexpected (Redux 6a5223a1 -interpreter)`, 0, 43 s | All 64 registers before and after, and what each operation returns, over 11.7 million operations: every documented command with sf/lm, all 256 MVMVA words, the 28 command words the game uses, boundary-biased inputs, register round trips, FIFOs, FLAG | One class is acknowledged (1800 vectors, "UNNAMED op:cmd"): for the 42 unnamed command numbers Redux raises a ReservedInstruction exception and the PC GTE does nothing (all registers agree); psx-spx is silent, so the reason is "the game uses none of them" (measured: 28 words, 262 sites), not a statement. Equal to Redux is not equal to hardware. No game function drives the GTE yet |
| 3 | `ROCK_NEO.EXE` read by LBA, SHA-1 right, copied into `ps1ram`, two `D_` symbols read the expected bytes | `make pc-cd`: `pc-cd: PASS (2 image(s), ROCK_NEO.EXE at LBA 172, SHA-1 per config/disc.us.yaml, 2 symbols, wrong LBA and wrong SHA-1 fail)`, 0, 2 s | The EXE found through the ISO 9660 directory and read with the game's own libcd call pattern over the drive model, on the original and on the rebuilt image; its 823,296-byte text segment at `ps1ram+0x10000`; two symbols reached through `syms.ld` equal bytes taken from the extracted EXE at run time; the two negative runs fail | The CD model is psx-spx-first with seven kept differences from Redux ("CD layer", "Assumptions"); no game code runs on it yet. Nothing here reads a stage overlay or a second EXE |
| 4 | An XA file decoded by the C decoder equals the Python reference; a human listen | `make pc-xa`: `pc-xa: PASS (2 image(s), XA1812E.XA at LBA 52979 (672 sectors), 40 streams, 1975680 samples sample-exact equal, a wrong filter and a history reset make the comparison fail)`, 0, 6 s (40 = 20 streams on each of the two images) | Every (file, channel) of `XA1812E.XA`, through the CD layer driven like the game, equals `xa_ref.py` sample for sample; two negative references differ in every stream | The reference is our own second reading of psx-spx (the same project, not Redux: Lua cannot capture the SPU's input). **The human listen is open (user check 1).** CdMix, timing against the frame clock and the other XA files are not covered |
| 5 | The pad read through `pad.c` into the PS1-layout buffer | `make pc-test`: `pc-padtest: PASS (351 checks; synthetic image of 60 sectors)`, `pc-padinput: PASS (410 checks; SDL 3, dummy video driver, virtual gamepad)`, 0, with the rest of `make pc-test` | Every pad bit, the measured buffer bytes, buffer lengths, vblank timing, SDL key events and a virtual gamepad into port 1's four bytes, chords, dead zone, unplug, multi-pad OR | The buffers the tests pass to `InitPAD` are the test's own host arrays, **not `ps1ram` objects** (a game `D_` buffer is a host address through `syms.ld`, so the call is the same, but this is not exercised). The pad bytes are 4-byte data, with no pointers, so "PS1 layout" is the byte values only. **A real keyboard/controller is open (user check 2).** Analog and DualShock modes are out of scope |
| 6 | One stage archive's chunks loaded verbatim; the C walk with `PS1_P` over IDX/EBD visits the same nodes as the Python reference | `make pc-data`: `pc-data: PASS (2 image(s), ST02.BIN, 157 archives / 173 walks with --all (all-fnv1a32 0x5F5FB992) and all 205 archives / 388 walks with all seven walks ...)`, 0, 9 s | `ST02.BIN` (IDX, EBD, HED, STG, MDT) and all 205 archives, from both images through the CD HLE; all 568 type-0 chunks across the 205 archives equal the extracted archive (kind, address, size, SHA-1) and sit in `ps1ram` at their load addresses (the other chunk types are stepped over: their loading and dispatch, e.g. to the GPU or SPU, are outside this test's evidence; "The loader" below); the C walks (seven formats, every pointer followed with `PS1_P` over `include/stagedata.h` records) equal `datawalk.py` line for line (counts and checksums); planted bad pointers, a wrong translation and a wrong checksum are caught | The Python and the C walks are one author's reading of the formats: equal node sets are a reproduction contract, not proof that a visited word is a pointer ("The walk tool and the checksum"). No game function consumes the data through `PS1_P` yet; R4 (callbacks in disc data) is open; the formats beyond the seven walks are not walked ("Open (not blocking)") |
| 7 | `make pc-check` green on all `src/main`; `make check` still green | `make pc-check`: `pc-check: 58 files compile clean, lint: 9 sites acknowledged` (historical, M6; m7-a110: `lint: 3 sites acknowledged`), 0, 4 s; `make check`: `make check: shift census: 5,829 main-range reference site(s) in 90 object(s) all acknowledged (abs-sym 5,009, word 810, lui 9, jump 1)` after `all 251 files byte-identical`, the `-G` tripwire and the disc check, 0, 12 s | Every PC-built source compiles on the host as 64-bit with `-Werror` on pointer/int casts; the lint holds; the PS1 side is byte-identical | `pc-check` is `-fsyntax-only` (the real compile is `make pc`'s `libgame.a`, whose game objects are the 165 of main's 1,147 functions that are C so far); *historical (M6):* 9 acknowledged sites incl. 7 pointer-bearing `extern`s. **Now (m7-a110): 3 acknowledged sites** (`addr` 1, `otmask` 1, `extern-ptr` 1: only `D_80098A80` is left under `extern-ptr`). Six of the seven were not objects needing native definitions but PS1-layout address words (`Cd_cur_request`, `Cd_request_tail`, `D_80087670` (a code-address table), `D_800987A4`, `D_80098938`, `D_800AD15C`): an 8-byte host pointer over a 4-byte PS1 slot corrupted the neighbouring word (the cause of the phantom sound command that stopped the PC at `func_8001AC58`). They are now `u32` fields followed with `PS1_P` / `PS1_FN` and written with `PS1_A` / `PS1_FN_ADDR` (C1), byte-identical on the PS1 (`make check`); `config/pc_native_data.yaml` is still empty |
| 8 | The test programs clean under ASan+UBSan | `make pc-san-test`: `pc-san: PASS (14 programs, 11 negative controls, ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1, disc checks ran, 28 s)`, 0, 33 s | 11 negative controls each stop with their report; every `make pc-test` program, the GTE replay (output equal to the normal build's) and `pc-cd`/`pc-xa`/`pc-data` on the sanitized programs are clean | Only the test and check programs run under the sanitizers (no game code yet); SDL3 is not instrumented; `ps1ram` is one array, so an overrun from one disc chunk into a neighbour inside it is not an ASan finding |

Also run: **`make smoke`** (the PS1 side, boot to the first stage on the rebuilt disc): `smoke: PASS build/us/MML.cue (title @f1805, menu @f2316, stage @f2368, live 450 frames, longest gap between game frames 14)`, 0, 54 s.
**`tools/ci_local.sh --pc`** on `429e228` (clean worktree: setup, tools, extract, make, check, hygiene, `pc-check`, `pc-test`, `pc-san-test`, `pc-cd`, `pc-xa`, `pc-data`, clean tree): `ci_local: 429e228: PASS (setup, tools, extract, build, check, hygiene, pc-check, pc-test, pc-san-test, pc-cd, pc-xa, pc-data, clean tree) in 269s, worktree removed`, 0 (the last PASS before this was on `7460e0d`)..
`make pc-vram` and `make pc-gte` need `make redux` and are not part of it (as stated under "Build and test").

**Where the criteria and the tests differ.** (1) §F.4 item 1 says "VRAM matches a Redux-rendered reference by hash or an agreed tolerance": the two exit scenes are exact `MATCH`es, but the tolerance that is in force for
the other scenes is the acknowledged list, which includes the 19 R9 scenes of ours with no psx-spx reason (above). (2) Item 5 says "into the PS1-layout buffer": tested with host buffers (above). (3) The M6 row of `docs/PLAN.md` lists "Redux vectors **and traces**":
vectors and VRAM comparisons exist, but no trace of game code runs (nothing runs: the PC build has no game logic until M7, whose first rung is a Redux-comparable RAM image). (4) The M6 row's "plays an XA file" is met as "decodes it sample-exact, and `pc_xaplay` queues
it into SDL's dummy audio driver"; hearing it is user check 1.

**Open user checks** (never run by an automated step):

```
build/pc/pc_xaplay --listen --cue disks/us/MML.cue --lba 52979 --count 672 --file 1 --channel 0     # check 1: listen (WAVs per stream: build/pc/xa/disks-us-MML/wav/)
build/pc/pc_padinput --interactive [--timeout SECONDS]                                               # check 2: a real keyboard / controller, needs a terminal, Escape ends it
```

**Carried into M7** (none blocks the D4′ decision; each has its detail where it is described):
- **The CD fidelity rule.** The CD layer applies the same hybrid rule as the GPU and GTE (psx-spx first, Redux only where psx-spx is silent, seven differences kept and listed) by default and by no recorded ruling of its own; the user may want to confirm it ("CD layer", "Assumptions [A] that are left, and psx-spx rules kept against Redux").
- **GTE unnamed commands** are no-ops (Redux raises an exception); the game uses none of the 42 numbers, so this matters only if a future caller does ("GTE", `config/pc_gte_acknowledged.yaml`).
- **GPU R14 and R8.** R14 (vertex plus drawing offset wrapped to 11 bits) is copied from Redux where psx-spx is silent, R8 (a slanted line's last pixel at the area's right/bottom) keeps psx-spx against Redux; neither is confirmed on hardware ("Comparing with PCSX-Redux", R8/R14), and R9's inexact fit is the same kind of open item.
- **D9, sound.** In the boot smoke the game calls 16 distinct libsnd/libspu entry points during boot, 21 by the title screen and the New Game menu and 23 by the first stage's opening (an Exec-breakpoint run on the rebuilt disc, 1,200 live frames); none has an HLE. Silent stubs are an unvalidated assumption, not a finding: some calls are result-bearing (`SsVabOpenHeadSticky`'s result is stored by `func_8001BB4C`, `SpuGetKeyStatus`'s is branched on by `func_8001A834`), so each consumer's contract must be read or probed first. Decided after the title boots (`docs/PLAN.md`).
- **R4, callbacks in disc data.** No typed field names a function entry; the other representations are not scanned and no consumer was read ("Callbacks and resident targets"). Callbacks that runtime code stores into main objects are open too.
- The 7 pointer-bearing `extern`s above, the `PC_HOOK(idle)` that ends the main loop's spin on `Frame_vsync_count` ("Clock and pad"), and the kernel threads the game uses (`OpenTh`, `ChangeTh`, `CloseTh`; no HLE yet).

## What is in `build/pc/`

| Path | What |
|---|---|
| `build.ninja` | `tools/pc/configure_pc.py`'s output (own generator, apart from `configure.py`) |
| `obj/<src path>.o` | one object per PC-built `src/**/*.c` (LOGO's is not built) |
| `libgame.a` | the game objects (`src/main`, `src/ovl`): an archive, so an object enters a link only when something references it |
| `libpcrt.a` | the runtime, `src/pc/**` except the test programs' directories: `runtime/ps1ram.c`, `runtime/clock.c`, `runtime/pad.c`, `gpu/`, `gte/`, `cd/` (image reader, drive model, ISO 9660 walk, SHA-1, XA), `data/` (the chunk loader and the data walks), `psyq/libgpu.c`, `psyq/libcd.c`, `psyq/libetc.c`, `psyq/libapi.c`, `psyq/libkernel.c`, `psyq/libgte.c`, `psyq/libsys.c` |
| `syms.ld` | `tools/pc/gen_syms.py`'s output: the data symbols (below); names and addresses only, never committed |
| `sdl3/` | SDL3's CMake build tree; `sdl3/install/` has the headers, `lib/libSDL3.a`, `lib/pkgconfig/sdl3.pc` |
| `pc_selftest` | the self-test program (`src/pc/selftest/`) |
| `pc_gputest` | the GPU test program (`src/pc/gputest/`): `libpcrt.a` and `arena.ld` only, no SDL3, no game code |
| `pc_cdtest` | the CD test program (`src/pc/cdtest/`): `libpcrt.a` and `arena.ld` only; builds its synthetic disc image under `build/pc/cdtest-work/` |
| `libpcsdl.a` | `src/pc/sdl/` (the SDL3 keyboard/gamepad input into the pad core): its own archive, because it needs the SDL3 headers and `libpcrt.a` does not |
| `pc_padtest` | the clock-and-pad test (`src/pc/padtest/`): `libpcrt.a` and `arena.ld` only; builds its synthetic disc image under `build/pc/padtest-work/` |
| `pc_padinput` | M6 exit test 5 (`src/pc/padinput/`): `libpcsdl.a`, `libpcrt.a`, `arena.ld` and the static SDL3, on the dummy video driver |
| `pc_datatest` | the chunk-loader and walk test (`src/pc/datatest/`): `libpcrt.a` and `arena.ld` only, archives built from a formula; `pc_datatest DIR` also writes every walk case's archive there (for `tests/test_data_check.py`) |
| `pc_datacheck` | the data exit-test program (`src/pc/datacheck/`): as `pc_datatest`; built by `make pc-data`, not part of the `pc` target; its output is under `build/pc/data/` |
| `pc_libgtetest` | the libgte/libsys/rsin-rcos test (`src/pc/libgtetest/`): `libpcrt.a`, `syms.ld` and `arena.ld`, no SDL3, no game data; `--real EXE OUT` is `make pc-gtelib`'s C side, its output is under `build/pc/gtelib/` |
| `pc_videotest` | the video test (`src/pc/videotest/`): `libpcsdl.a`, `libpcrt.a`, `arena.ld` and the static SDL3, synthetic VRAM and SDL's dummy video driver, no game data; writes PNGs under `build/pc/videotest-work/` ("Video") |
| `pc_functest` | the FUNCTIONAL equivalence tests (`src/pc/functest/`): `libpcrt.a`, `libgame.a`, `libpcovl.a`, `libpcstubs.a` in one group, `syms.ld` and `arena.ld` under `--gc-sections`, no SDL3, synthetic data in `ps1ram`, no game data ("FUNCTIONAL equivalence tests") |
| `pc_game` | the game program (`src/pc/game/`): `libgame.a`, `libpcovl.a`, the closure's stubs, `libpcsdl.a`, `libpcrt.a`, `syms.ld`, the static SDL3; `--window` and `--dump-frame` ("Video"); its PNGs are under `build/pc/frames/` |
| `pc_cdcheck` | the CD exit-test program (`src/pc/cdcheck/`): as above plus `syms.ld`; built by `make pc-cd`, not part of the `pc` target; its output is under `build/pc/cd/` |

`build/pc-san/` (`make pc-san`) has the same layout (objects, archives, `syms.ld`, every program above including the three check programs) plus `pc_santest` (the negative controls); its SDL3 is `build/pc/sdl3`'s.

Compiler: host `gcc -m64 -O2 -g -DVERSION_PC -DNON_MATCHING -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie
-fcommon -fdata-sections -ffunction-sections` plus, for a game source, the preprocessor flags of its unit
(`config/compilers.yaml`, derived by `pc_check.gcc_flags`: `-Iinclude`, `VERSION_US` replaced by `VERSION_PC`,
`-undef`/`-nostdinc` dropped). Warnings: game sources `-Wall` minus the unused-variable family, with the two cast warnings
(`-Wint-to-pointer-cast`, `-Wpointer-to-int-cast`) as errors; the runtime (`-Iinclude -Isrc/pc/runtime -Isrc/pc/gpu`) and the two test programs `-Wall -Wextra -Werror`.
`make pc-check` additionally treats `-Wtype-limits` (an unsigned tested `>= 0`/`< 0`) as an error on the game sources it compiles; the PC build itself does not.
`INCLUDE_ASM`/`INCLUDE_RODATA` expand to nothing under `VERSION_PC` (`include/include_asm.h`): a function still spliced from
asm does not exist in the PC binary, a jump table is the host compiler's own. `-fcommon` keeps the PS1 compilers'
tentative-definition model (the same C may define `u8 x[4];` in two files). Link: `gcc -m64 -no-pie`, the objects of the
program, `libpcrt.a`, `libgame.a`, `syms.ld`, `-T src/pc/runtime/arena.ld`, then SDL3 from its own pkg-config file
(`--static --libs`).

## SDL3

Release 3.4.16, source tarball `SDL3-3.4.16.tar.gz` from the official libsdl-org release (tag `release-3.4.16`), pinned by
sha256 in `tools/tools.lock` as `sdl3-src` (installed to `bin/sdl3-src` by `tools/fetch.py`, which `make tools` runs).
`tools/pc/build_sdl3.py` builds it with CMake + Ninja: Release, `SDL_SHARED=OFF`, `SDL_STATIC=ON`, tests, examples and docs
off, from the installed amd64 development packages (no apt, no sudo; Homebrew's prefix is ignored). SDL3's configure step
decides the backends from what is installed; `build/pc/sdl3/configure.log` has the list. The two optional features whose
development packages are deliberately not installed are switched off explicitly (`SDL_X11_XTEST=OFF`, `SDL_PIPEWIRE=OFF`;
configure otherwise fails on the missing XTEST package). Enabled here (3.4.16, configure log):

| | |
|---|---|
| Video | `dummy`, `offscreen`, `x11`, `wayland`, `kmsdrm` (x11, wayland and kmsdrm load their libraries dynamically) |
| Audio | `alsa`, `pulseaudio`, `sndio` (all dynamic), `disk`, `dummy` (no PipeWire, no JACK) |
| Joystick | `hidapi`, `linux`, `virtual` |
| Camera | `v4l2`, `dummy` |
| Graphics | OpenGL, OpenGL ES, Vulkan |

Optional, not needed: `sudo apt install libpipewire-0.3-dev libxtst-dev` (simulated: 3 new packages, 0 removed, amd64 only)
would allow a native PipeWire audio backend and XTest input injection; the Pulse and ALSA backends work without them.
No i386 package is used. `build_sdl3.py` touches the install's declared outputs after `cmake --install` (which keeps the
source headers' old mtimes), so a second `make pc` is a ninja no-op.

## Data symbols

Stage 1 of docs/PLAN.md §2.7's data model: data that is not yet C stays in the PS1 RAM image, by name.
`tools/pc/gen_syms.py --elf build/us/main.elf --out build/pc/syms.ld OBJECT.o ...` reads the matching build's main ELF
symbol table (names, types, values; no section contents) and writes one linker line per symbol:

```
PROVIDE(D_800C3560 = ps1ram + 0xC3560);     /* main RAM: ps1ram + (address & 0x1FFFFF) */
PROVIDE(<name> = g_scratch + 0x48);         /* scratchpad window: g_scratch + offset */
```

- **Which symbols.** Global, a C identifier (no `.NON_MATCHING` twins, no `.L` labels), in main RAM
  (0x80000000-0x801FFFFF) or the backed scratchpad (0x1F800000 + 0x2000), and data: an ELF `OBJECT` (splat/cc1 names such as
  `D_800C3560`, named ones such as `Game_stage`, `Cd_state`) or splat's absolute `NOTYPE` `D_xxxxxxxx` names. Jump tables
  (`jtbl_`) are left out: a `switch` compiled by the host compiler builds its own.
- **Function symbols** (`FUNC`, including the absolute `D_` names splat marks as functions) are never emitted: the PC
  binary contains only C. A reference to a function that is not C yet stays an undefined-reference link error; M7's
  `pc_missing_func` stubs and `tools/pc/closure.py` will list and cover those.
- **Overlay-window addresses.** Main's lists name some addresses at or above 0x800D8800/0x80100000; they map to `ps1ram` like
  any other (chunk data lands at the same offsets). The overlay payloads' own symbol tables are not read yet (main only).
- **C-defined symbols are dropped.** The generator reads the PC objects it is given (`libgame.a`'s and the runtime's, not
  the self-test's): a global, weak or common symbol one of them defines is not emitted. `PROVIDE` also means a name is
  defined only when something references it and no object defines it, so an object's own definition always wins and the
  executable carries only the symbols the linked code uses. The file is an ordinary input file of the link, not a `-T`
  script (a linker script given as an input file extends the default script).
- A symbol listed twice at different addresses is an error. Output is sorted (address, name), deterministic, and under
  `build/pc/` (gitignored).

## The arena

`src/pc/runtime/arena.ld` (a fragment: `-T arena.ld` with `INSERT AFTER .bss` keeps the host default script) defines one
output section `.ps1arena`, 4096-aligned, holding `.ps1ram` (the `ps1ram` array) and then `.psxprim` (buffers natively
defined C owns for the GPU, `PRIM_BUF(name, size)` in `include/ps1ptr.h`), contiguously; `g_arena` is its base and
`g_arena_end` its end. It asserts at link time that the arena is at most 16 MiB (an ordering-table link is a 24-bit byte
offset from `g_arena`) and that `ps1ram` is at its start. Both sections are NOBITS (`@nobits` from the compiler on), so
the 2 MiB take no file space. `PS1_ARENA_OFF(p)` (`ps1_arena_off`) is a pointer's offset, fatal outside the arena.
`PRIM_BUF` is defined on the PC side only.

## Address translation

`include/ps1ptr.h` declares, `src/pc/runtime/ps1ram.c` defines, `ps1_to_host(u32)` and `ps1_from_host(const void *)`;
`PS1_P(T, v)`, `PS1_A(p)` and `MEMMAP_PTR(addr)` call them on `VERSION_PC`. The constants are in `include/memmap.h`
(`PS1_RAM_SIZE`, `PS1_KSEG0_BASE`, `PS1_KSEG1_BASE`, `PS1_KUSEG_BASE`, `PS1_SCRATCH_BASE`, `PS1_SCRATCH_SIZE`).

| PS1 address | `ps1_to_host` gives |
|---|---|
| 0 | `NULL` (and `NULL` gives 0) |
| KSEG0 0x80000000-0x801FFFFF | `ps1ram + (addr & 0x1FFFFF)` |
| KSEG1 0xA0000000-0xA01FFFFF | the same byte of `ps1ram` (the uncached view of the same RAM) |
| 0x1F800000-0x1F801FFF | `g_scratch + (addr - 0x1F800000)` |
| anything else, including KUSEG 0x00000000-0x001FFFFF | **fatal**: a message naming the value, then `abort()` |

`ps1_from_host` accepts a pointer inside `ps1ram` (gives the KSEG0 address) or inside `g_scratch`; `NULL` gives 0; any other
pointer (including a `PRIM_BUF` buffer, which lives in the arena but is not PS1 RAM, and one-past-the-end of either image)
is fatal. The fatal path is on in every build type (no `assert`, no `NDEBUG`).

`PS1_FN(T, v)` (`include/ps1ptr.h`) is for a PS1 *function* address read from data (a dispatch-table entry, a callback slot),
called as `T`, a typedef of a function type (`typedef void ObjCall(ObjHdr *);`): `PS1_FN(ObjCall, tbl[k])(obj)`. On the PS1 it is `((T *)(v))`, the same expansion as
`PS1_P` (identity cases in `tests/test_ps1_macro_identity.py`). On the PC `PS1_P` would map a code address to a pointer into
`ps1ram` *data*, and the call would crash without a word; `PS1_FN` goes through `pc_ps1_fn(u32)` (`ps1ram.c`) instead, which
today always aborts with "R4: no native function registered for PS1 address 0x%08X". It is the one place a native function
table goes later (R4, M7); none exists yet. Tables of code addresses are `u32[]`, never arrays of function pointers.

Decisions:
- **KSEG1 is accepted**, as a mirror of RAM: code that wants an uncached view of a buffer (DMA, GPU) addresses it at
  0xA0000000 on the real machine, and it is the same bytes. The way back is always KSEG0.
- **KUSEG is not accepted.** The PS1 mirrors RAM at 0x00000000 too, but nothing in the game is known to use it, and a
  small integer that reaches `ps1_to_host` (a flag or an index read as a pointer) is far more likely to be a bug than a
  KUSEG address: failing loudly is worth more than the mirror. If a use appears, adding it is one line (a third range
  test) and a row here.
- **End addresses are fatal** (0x80200000, 0x1F802000, one past either image): an end bound is compared as an integer, not
  translated. `ps1_from_host` of one-past-the-end would also be ambiguous with the start of the next object.
- **The scratchpad is 0x2000 bytes**, not 1 KiB: literals up to 0x1D80 occur in the game (docs/PLAN.md §2.7). The
  hardware registers at 0x1F801000 are not modelled; an access is a scratchpad access here.
- A test hook (`ps1_set_fatal_hook`, `src/pc/runtime/runtime.h`) lets a test catch the error instead of aborting; game code
  never includes that header.

C5 applies to the runtime too: it names no literal PS1 address, only the `memmap.h` constants.

## Data model

Task pcdata (M6 task 6, r1 and the r2 fix round). Replaces the upper bounds of the r3 study (308,722 address-like words, "82%
intra-chunk") with a classification that says **what was measured and at what evidence level**, and says what the D10 model
(data in `ps1ram` with PS1 layout, `PS1_P` at access, overlays linked natively) has to do for each kind. Everything here is
measured with `tools/pc/datawalk.py` over `extract/us/disc/CDDATA/DAT/` unless marked *inferred*; the per-format layouts are in
`docs/formats/` (`idx.md`, `hed.md` for HED and HD2, `stg.md`, `mdt.md`, `ebd.md`, `pbd.md`; MSG is text and has no file).

### Evidence levels

Reachability from a root is a fact; pointer status is not. A walk that follows every in-range aligned value from a root reaches
any planted value (a control: a valid EBD header over a zero body accepted 100 of 100 random in-chunk values), so reaching a
word proves nothing about it. The survey uses three levels, and the tool prints them:

| level | meaning | census classes |
|---|---|---|
| **confirmed pointer** | a field at a fixed position of a decoded record (the position itself validated, e.g. the sublists tile exactly) whose target passes structural tests that can reject it (grid, region, phase, exact value, key equality); a failed test is a finding, and the chunk's fields are demoted to candidates | `conf-intra`, `conf-inter` |
| **candidate (inferred)** | an in-range value the walk reaches, or a typed position with only a range test: no independent test validates it; counted, never asserted | `cand-typed`, `cand-closure-table`, `cand-closure-mixed`, `cand-record` |
| **not a pointer** | only where a decoded field says so: a key field whose value a HED/HD2 record carries for the same node | `np-key` |
| **unresolved** | an address-like word no decoder claims; where its value lands is all that is known | `unres-intra/chunk/main/low/ovl` |

The tests per class, and how weak or strong they are, are in "How each class is known". No consumer code was read for any class
(access addresses are noted where r1 measured them); a consumer that reads a field as an address would raise a candidate to
confirmed, a trace in PCSX-Redux of which loaded chunk words are used as addresses would do it for a whole kind.

### What an "address-like word" is

An aligned u32 of a type-0 chunk's payload in 0x80000000-0x801FFFFF. 568 chunks of the 205 archives (412 distinct payloads,
by SHA-1 and load address) hold **308,722** of them (255,528 in the distinct payloads). The 568 chunks are the 51 code
overlay instances (44 distinct, kind BIN) and 517 data chunks. STG's packed pointers (an 8-bit tag, not 0x80, over a 24-bit
address) are not address-like by value: they are counted apart (`packed-confirmed`).

### Classification

Per instance (every chunk of every archive; compare r3's 308,722). Columns are the chunk kinds.

| class | IDX | HED | HD2 | STG | MDT | EBD | PBD | MSG | total |
|---|---|---|---|---|---|---|---|---|---|
| chunks (instances / distinct) | 37 / 31 | 37 / 30 | 8 / 6 | 39 / 32 | 37 / 31 | 136 / 111 | 94 / 72 | 129 / 55 | 517 / 368 |
| confirmed, into its own chunk (typed field) | | | | 29,181 | 37 | 136 | | | 29,354 |
| confirmed, into the archive's STG chunk | 23,081 | 3,891 | 82 | | | | | | 27,054 |
| **confirmed pointers** | 23,081 | 3,891 | 82 | 29,181 | 37 | 136 | 0 | 0 | **56,408** |
| candidate: typed position without an independent target test (EBD header slots not at the end of the header) | | | | | 166 | 6,421 | 509 | | 7,096 |
| candidate: reached by the walk, in a pointer-table node | | | | | | 100,047 | 3,311 | | 103,358 |
| candidate: reached by the walk, in a mixed node | | | | | | 82,701 | | | 82,701 |
| candidate: record-array word that passes the stride test | | | | 10,540 | | | | | 10,540 |
| **candidates** | 0 | 0 | 0 | 10,540 | 166 | 189,169 | 3,820 | 0 | **203,695** |
| not a pointer: key field equal to its node's key | | 30 | | 30 | | | | | **60** |
| unresolved: lands in the resident image (0x80010000-0x800D9000) | | | | 369 | 6,992 | 776 | 18 | 14 | 8,169 |
| unresolved: lands below 0x80010000 | | | | 1,113 | 9,362 | 4,863 | 86 | 12 | 15,436 |
| unresolved: lands in an overlay window outside every chunk | | | | 240 | 181 | 1,034 | 39 | | 1,494 |
| unresolved: lands in another chunk of the archive | | | | 16 | 3,852 | 15 | 1 | | 3,884 |
| unresolved: lands in its own chunk, unaligned | | | | | | 21 | | | 21 |
| **unresolved** | 0 | 0 | 0 | 1,738 | 20,387 | 6,709 | 144 | 26 | **29,004** |
| all | 23,081 | 3,921 | 82 | 41,489 | 20,590 | 196,014 | 3,964 | 26 | 289,167 |
| STG packed pointer words, confirmed (not address-like by value) | | | | 43,230 | | | | | 43,230 |

Per distinct payload (non-BIN total **238,733**): **46,191 confirmed** (IDX 18,366, HED 3,229, HD2 67, STG 24,387, MDT 31, EBD
111), **170,034 candidates** (STG 8,496, MDT 142, EBD 158,043 = 152,694 closure + 5,349 header slots, PBD 3,353), **60 not-pointer keys**, **22,448 unresolved**
(3,791 in another chunk, 5,233 in the resident image, 12,167 below 0x80010000, 1,239 in overlay windows, 18 unaligned in
their own chunk), plus 35,836 confirmed packed pointers. Per kind: IDX 18,366, HED 3,259 (3,229 + 30 keys), HD2 67, STG 34,360
(24,387 + 8,496 + 30 + 1,447), MDT 15,558 (31 + 142 + 15,385), EBD 163,638 (111 + 158,043 + 5,484), PBD 3,473 (3,353 +
120), MSG 12. BIN (code overlays, not a data kind, linked natively): 18,650 (16,063 distinct) in their own payload, 788 (619) in
the resident image, 84 (81) below 0x80010000, 33 (32) in the overlay windows: 19,555 (16,795), not classified.

### How each class is known

Chance is the probability that a random 4-aligned value inside the chunk passes the test alone.

| class | position (decoded) | tests that can reject | chance per field | passes |
|---|---|---|---|---|
| IDX record `node` | 12-byte records | target in an STG chunk of the archive, on the 0x30 node grid, below the decoded node count; sublists the node names are sublists the STG decoder tiled | 0.1%-1.1% per STG chunk | 18,366 of 18,366 |
| HED/HD2 record `node` | 8-byte records to a `{0,0}` terminator | the same grid test, node 0 excluded, plus **key equality** (a 32-bit value) | 0.1%-1.1% and 2^-32 | 3,296 of 3,296 (3,973 per instance; HED and HD2) |
| STG `sub[]` | 0x30-byte nodes (N found exactly) | targets are the sublists, which **tile the span exactly**, none past the chunk | tiling: all-or-nothing per chunk | 32 of 32 chunks |
| STG `pA`/`pB` | same | 4-aligned, at or after the end of the sublists, **one 16-byte phase per chunk** | 1/4 per extra distinct target | 32 of 32 chunks (1,906 targets) |
| STG packed pair words | pairs of the tiled sublists | target in the chunk, at or after the end of the sublists, before the first `pA`/`pB` target, on an 8-byte step from the end of the sublists | 0.27-0.48 | 35,836 of 35,836 |
| MDT first `run` | count-prefixed 8-byte entries | exactly the end of the header | one in the chunk's word count | 31 of 31 chunks |
| EBD header slot **equal to the end of the header** | count-prefixed 16-byte records | head top byte 0, `p0` non-null, `p1`/`p2` null for kinds 16/96/128/224, 4-aligned in the body (the shape rules), and the slot's value is **exactly the end of the header** (the lowest slot of the chunk must be, 111 of 111 chunks) | the exact test: one in the chunk's word count | 111 slots of 111 chunks (136 per instance) |
| EBD header slots **not** equal to the end of the header | the same records | the shape rules only: they reject an out-of-range, unaligned or wrong-slot value, not a planted in-body address (a control plants 100 of 100 random aligned values in `p1`/`p2`: none confirmed) | none independent | not confirmed: `cand-typed`, 5,349 slots in the unique payloads (6,421 per instance) |

What the confirmed tests do **not** do: parse the target. IDX, HED, HD2 and STG sublist targets are parsed nodes; the STG
`pA`/`pB`, packed, MDT and EBD targets are not parsed (their regions are undecoded), so those are "field at a decoded position
with a structural test that can reject it". A field is published as confirmed only after the checks it rests on succeeded, and a
failed check demotes what depends on it (STG: a sublist that does not parse or tile, or a non-null `pA`/`pB` that is unaligned or
leaves the chunk, leaves the `pA`/`pB` words (the failed one stays at its typed position) and every region-dependent class `cand-typed` / `packed-candidate`, with no `stg-recarr` node and no record-array
candidates; the walks follow only tiled sublists; an IDX pointer to a node that names an untiled sublist is a finding and a
candidate). Today every test passes, so nothing is demoted.

**Candidates:**

- `cand-closure-*` (EBD, PBD interior): words in nodes the walk reaches from the header slots, whose value is a 4-aligned
  in-body target (`docs/formats/ebd.md`). Reachability, not validation (planted values are reached too). The walk reaches every
  in-body aligned word of 111 EBD and 72 PBD payloads (0 left over), the extra tests (alignment, at or after the header's end,
  inside a reached node) reject 0 words, and 83,481 + 2,921 of the words (unique) sit in pointer-table nodes: nodes made only
  of in-body words and zeros, a shape random data rarely has but a table of 16-bit ids with small values can also have. Not
  confirmed.
- `cand-record` (STG record arrays): 8,496 unique words (10,540 per instance) pass the stride test (offset 8 of a 16-byte
  record counted from the first `pA`/`pB` target, target aligned at or after that target; chance 1/4 for the offset; 4,559 land
  on a record start). The stride is inferred and the records are not decoded.
- `cand-typed`: EBD header slots not exactly at the end of the header (5,349 unique, 6,421 per instance: the shape rules do not
  validate their targets and the interior is not parsed; a target-layout or consumer test would promote them), MDT runs after
  the first (142 unique), PBD header words (432). The PBD header is defined as the words before the first target, so it cannot
  reject anything. `packed-candidate` (STG packed words the tiling or region tests did not confirm) is 0 today.

**Not a pointer** (`np-key`, 60): HED/HD2 key fields and the STG node keys they equal; the key meaning is an id by the equality.

**Unresolved:** everything else. Appearance (colour pairs 0x800C800C/0x80008000 in MDT runs, repeated constants in EBD leaves,
STG ids) suggests constants, and the neighbours of 14,653 of MDT's 15,385 words are similar, but no decoded field or consumer says
so, so none of it is called "not a pointer". A load-time relocation that treats those words as addresses would change them; the
D10 model leaves them as they are because it translates at access.

### Targets, by where they land

| target | confirmed | candidates | unresolved | treatment |
|---|---|---|---|---|
| its own chunk | 29,354 per instance | 203,695 (in-chunk by construction) | 21 unaligned (EBD) | `PS1_P` at access |
| the archive's STG chunk (IDX/HED/HD2) | 27,054 | | 3,884 land in a chunk of the archive (the stage code overlay shares the 0x80100000 window with MDT cell data by value) | `PS1_P` at access |
| **the resident image (main EXE, 0x80010000-0x800D9000)** | **0** | **0** (candidates are in-chunk by construction) | **8,169** (5,233 distinct payloads); by main section, the 5,277 distinct-payload words that land there (those 5,233 plus 44 `np-key` key words): .text 1,195, .data 2,059, .sdata 1,214, .bss 292, .rodata 44, tail 473 | open: see "Main-EXE objects" |
| overlay windows outside every chunk | 0 | 0 | 1,494 (1,239) | open: function entries are scanned below |
| below 0x80010000 | 0 | 0 | 15,436 (12,167) | small values and colour words by appearance |

The resident-image row split by main section for the distinct payloads (from `datawalk --callbacks`): HED .bss 8, .text 14
(the key words, counted `np-key`); STG .bss 31, .data 15, .rodata 26, .text 241, tail 5; MDT .bss 114, .data 1,974, .rodata 5,
.sdata 1,214, .text 517, tail 446; EBD .bss 136, .data 69, .rodata 12, .text 405, tail 22; PBD .bss 3, .data 1, .text 13; MSG
.rodata 1, .text 5. The split is by value; no symbol is named unless a word equals one exactly (below).

### Callbacks and resident targets (risk R4, open)

`datawalk --callbacks` takes the symbol tables of the built `main.elf` and the 44 overlay ELF files (a default run requires
exactly that inventory; an explicit `--elf` list is a partial run and says so; a missing file or an ELF without a usable
symbol table is exit 2): 9,177 function entry addresses (1,744 in the resident image) and 2,683 main data symbols (`D_*`,
`jtbl_*` in the resident image). For every distinct non-BIN payload it counts words equal to a target in **these
representations only**: aligned u32; top byte 0x00/0xA0 with the same low 24 bits (KUSEG/KSEG1 alias); any other top byte
with the same low 24 bits (the STG tag form); a u32 at an offset of 2 mod 4; two halfwords of one aligned 16-byte window read
as high and low halves. Each count comes with a decoy (the same scan with bit 18 of every target flipped: the count
expected by chance), and a target inside a data chunk of the archive is not counted (the chunk is loaded there). **Not
covered:** byte offsets 1 and 3, a split across windows, any address computed by code, tables of indices; and no consumer was read.

| form | result |
|---|---|
| aligned, function entries | IDX, HED, HD2, STG, PBD, MSG 0 words. MDT 13 words (5 values: 0x80108008 x6, 0x8012800C x3, 0x8010010C x2, 0x8010025C x1; decoy 51 words, 9 values); EBD 15 (4 values: 0x80111170 x7, 0x8012800C x4, 0x80080000 `ChangeClearPAD` x3, 0x80116F08 x1; decoy 9, 8 values). All in cell data runs or `leaf` nodes, repeated; at decoy level |
| aligned, main data symbols | IDX, HED, HD2, STG, PBD 0; MDT 4 words (D_80098008, D_8009800C x2, D_80098020), EBD 8 (D_800813F0 x8), MSG 1 (D_80010000); decoy 0, 3, 0 words |
| the other forms | not interpretable: e.g. function entries tagged form STG 7,621 words (414 values) against a decoy of 1,464 (201), EBD 3,176 (260) against 2,589 (203), kuseg STG 1,929 (114) against 323 (38); split MDT 370 (54) against 1,347 (42); unaligned at or below decoy except STG (2 words, 1 value, against 0); the data-symbol counts show the same pattern (MDT split 386 words, 8 values, against 41, 2). Byte-pattern constants repeat (the most frequent STG tagged hits are repeated values such as 0x1010xxxx words), the function set is dense in the overlay window, and the decoy has another density: the counts neither show nor exclude a reference |

So: **no typed field and no 4-aligned 0x80xxxxxx word names a function entry in a pointer field; the data scans do not
establish that no callback or resident reference is stored in other representations**. What was found elsewhere (code overlays,
natively linked): the 31 stage overlays' `.data` holds 7,648 words equal to the overlay's own function entries (callback and
dispatch tables; 37 more in the SHL overlays, 13 in SUPPORT), 390 equal to main function entries, and the heads of the stage
overlays (and SUPPORT) hold 4,504 (73) pointers into their own chunk; they become C initialisers once the overlay is C (M7).
**R4 stays open** for disc data in the unscanned representations and for callbacks that runtime code stores into main
objects. A function address read from data is called through `PS1_FN` ("Address translation"), which looks the address up in the R4 table ("R4 table") and aborts, naming the nearest functions, when it is no entry. What would close it: the consumer code of each kind (EBD loader at 0x8002FA38, the MDT consumer, STG and IDX consumers
at 0x8003777C, 0x800219C4, 0x80022278, 0x8003A67C, 0x8003AC28) read for what is done with each field, or a PCSX-Redux trace
of the loaded words that are used as a jump or memory base.

### Treatment per target kind under D10

The D10 treatment is the same for every tier (`u32` fields typed per consumer, `PS1_P` at access); the tier says how much
the field roles are known and so how much risk a consumer's typing carries.

| kind | words (per instance) | treatment | cost | risk |
|---|---|---|---|---|
| IDX records, HED/HD2 records (confirmed inter-chunk) | 27,054 | the record is a `PS1_LAYOUT` struct (IDX 12, HED/HD2 8 bytes) with `u32 node`; the consumer follows it with `PS1_P(StgNode, v)` (C1); the chunks stay in `ps1ram` at their load addresses | one accessor per consumer: main functions at 0x8003777C (IDX family), 0x800219C4, 0x80022278 (STG node base and HD2), 0x8003A67C, 0x8003AC28 (HED) | low: confirmed, grid- and key-checked |
| STG nodes and sublists (confirmed intra) | 29,181 | same: `u32` fields, `PS1_P(StgNode/StgSub, v)`; node 0x30 bytes, sublist header and pairs `PS1_LAYOUT` | one struct each, same consumers | low |
| STG packed pairs (confirmed) | 35,836 unique (43,230) | a helper `PS1_PACKED_P(T, v)` = `PS1_P(T, PS1_KSEG0_BASE \| ((v) & ((1u << 24) - 1)))` and the tag `v >> 24`; the mask is spelled `(1u << 24) - 1` because the `otmask` lint forbids the literal 0xFFFFFF outside `libgpu.h` (and `addr` the literal 0x80000000: use `PS1_KSEG0_BASE`) | one macro | low-medium: weak per-field tests, tag meaning undecoded |
| STG record arrays (candidates) | 10,540 | `u32` fields in typed records once a consumer is decompiled; undecoded today | proportional to the consumers | medium: the stride is inferred |
| EBD header slots (136 confirmed at the end of the header, 6,421 `cand-typed`) | 6,557 | `u32` slots in the 16-byte record, `PS1_P` per consumer | one struct | medium: the targets are not parsed and only the slot exactly at the end of the header has an independent test |
| EBD and PBD interior (candidates) | 186,059 (EBD 182,748 + PBD 3,311; plus 509 PBD header words as `cand-typed`) | the same, per consumer, once the node formats are decoded from the consumer. **The walker's reached set is not an oracle for which words are pointers**: each consumer's decode decides; a `datawalk` census run after a consumer is decompiled says whether it translates exactly those fields | the bulk of the work, spread over the consumers (enemy/event loader 0x8002FA38 first) | medium-high: no format decode, no confirmation |
| MDT header `run` | 37 confirmed + 166 candidates | typed `u32` + `PS1_P` (2-byte alignment: `u8 *`/`u16 *`) | one accessor | low |
| unresolved (29,004 words) | | **never translated by a load-time scan**: a typed struct with a `u32` field keeps them as integers; whether any is a pointer is open until the consumer evidence above | none | a consumer decompiled with a pointer type for a constant; `PS1_P` of 0x800C800C is not an error, it is a wrong read (KSEG0 range accepted) |
| code overlays (BIN) | 18,650 own, 788 main | none: native objects; head tables and `.data` pointer tables are C initialisers, references to main are link symbols (`syms.ld` for data, C for functions) | M7 | callbacks in `.data` need the function to be C before the overlay links |

The unresolved words are the measured argument against load-time relocation only so far as their appearance goes: value
alone cannot tell them from pointers, and 29,004 words would be rewritten if they were constants; translate-at-access (D10)
never needs to decide.

### Main-EXE objects that must stay ps1ram-backed

By rule B.1 stage 3 (the target of an address stored in disc data stays ps1ram-backed): **no confirmed pointer targets the
resident image** (0 of 56,408), and candidates are in-chunk by construction. **8,169 unresolved words (5,233 in distinct
payloads) land in the resident image by value**, so the list is *not established empty*: it is "none confirmed, unresolved by
representation". Conservative until the consumer evidence settles it: the words that equal a main object **exactly** are
MDT D_80098008, D_8009800C, D_80098020, EBD D_800813F0 (8 words) and MSG D_80010000 (five data symbols); all sit in runs of
constants by appearance, none in a decoded pointer field. Keep those five objects ps1ram-backed (they are not candidates for a
native C definition under B.1 stage 3) until a consumer or trace shows they are constants. What would settle the whole row: the
consumer decode of MDT cell data and EBD leaves, or the Redux trace above.

`ChangeClearPAD` (0x80080000, 3 words in EBD leaves) is not on this list: it is a function (`include/psyq/libapi.h`), so the data
placement rule does not apply to it, and keeping PS1 code bytes in the arena would not make a stored function address callable
by the native build. The three words belong to the open R4 callback discussion above. If consumer evidence ever shows that one
is a callback, it has to resolve to the native/HLE function (`ChangeClearPAD`'s HLE implementation) through the eventual
callback mechanism, not through ps1ram placement; until then they are unresolved words in leaf nodes, repeated constants by
appearance.

What stays in `ps1ram` regardless is the memory the disc data lives in, which has no main symbol: the chunk windows. Main code
addresses them by literal (C5: `memmap.h` constants):

| window | content | load addresses |
|---|---|---|
| HD2 / HED | script header tables | 0x80139F00 / 0x8013A000 |
| MSG | message text | 0x80153000 (53 distinct payloads), 0x801E4000, 0x801F2000 |
| IDX | map index | 0x8015C000 |
| MDT | tile map | 0x80164000 |
| EBD | enemy/event data | 0x8016C000, 0x80190000, 0x801F2000 |
| STG | script graph | 0x80194000, 0x801F6000 (SUPPORT) |
| PBD | player body parts | 19 addresses 0x800D9D00-0x800FF400 |
| BIN | overlay code and data | 0x800D8800 (SHL), 0x80100000 (stage), 0x801D8000 (SUPPORT) |

These are ranges of the arena, not objects: the PC runtime owns them (the chunk loader writes them; consumer code reaches
them through `PS1_P`). Main objects that hold a pointer *to* a chunk (a work block with a `u32` field naming a node) are C1/C2
fields and can be natively defined; objects that are DMA or CD-read targets or raw-copied from disc (the file table at
0x80082CD0, sound and VAB buffers) stay ps1ram-backed for those reasons (task 7), not because of the data model.

### The walk tool and the checksum

`tools/pc/datawalk.py` (CLAUDE.md row; `tests/test_datawalk.py` on synthetic chunks, including planted-value controls) loads an
archive's type-0 chunks into a 2 MiB image and walks each format from its root, printing per chunk

    <archive> <KIND>@<load address> <node type>=<count> ... nodes=<distinct addresses> fnv1a32=0x........

`fnv1a32` is defined as: the distinct node addresses of all node types, each reduced to its RAM-image offset (`address &
0x1FFFFF`), sorted ascending, written as little-endian u32 and hashed with 32-bit FNV-1a (basis 0x811C9DC5, prime 0x01000193,
one xor-then-multiply per byte). Node types per walk: IDX `idx-rec`, `stg-node`, `stg-sublist`; HED/HD2 `hed-rec`/`hd2-rec`,
`stg-node`; STG `stg-node`, `stg-sublist`, `stg-recarr`; MDT `mdt-hdr`, `mdt-run`; EBD `ebd-rec` and the reached nodes
`ebd-leaf`/`ebd-ptrtab`/`ebd-mixed`; PBD `pbd-hdr` and `pbd-leaf`/`pbd-ptrtab`/`pbd-mixed`; the definitions of the roots, the
reachability walk (T, intervals, shapes) and each rule are in the tool's docstrings and `docs/formats/`.

**What the checksum certifies, and what it does not.** It is a *reproduction contract* for task 11: a C walk over a chunk in
`ps1ram` that visits the same node set through `PS1_P` and prints the same line has read the same structure as the Python
walk. It does **not** certify that every visited word is a pointer: the EBD and PBD nodes are intervals of a reachability
walk, so the set is a deterministic traversal, not a decode, and it changes (once, in the commit that decodes the format)
when a format's node classes become typed ones. The evidence level of a word is the census class, not membership in the walk.

`--all` runs the IDX and EBD walks over every archive that has one (157 archives): last line
`datawalk: 157 archives, 173 walks, 211371 nodes, 0 findings, all-fnv1a32=0x5F5FB992`, exit 0. With all seven walks
(`--walks idx,ebd,hed,hd2,stg,mdt,pbd`; 179 archives): `datawalk: 179 archives, 388 walks, 240097 nodes, 0 findings,
all-fnv1a32=0xB83E8393`. `all-fnv1a32` is the FNV-1a of the per-walk checksums as little-endian u32 in output order. The
IDX and HED/HD2 walks also report the findings of the STG chunk they follow into, so an invalid STG pointer makes the default
run exit 1. `--census` prints the table above (per instance and per distinct payload, with the totals per evidence level);
`--callbacks` the survey of the previous section (it needs `make`'s ELF files).

### The C walk and the chunk-load test (M6 task 11, exit test 6)

**Sources in the tree.** `src/pc/data/chunk.{c,h}` (the loader, in `libpcrt.a`), `src/pc/data/datawalk.{c,h}` (the seven walks), the
record types in `include/stagedata.h` (`IdxRecord` 12 bytes, `HedRecord` 8, `StgNode` 0x30, `StgSubHead` 4, `MdtEntry` 8, `EbdRecord`
16; each with `PS1_LAYOUT`, a static size assert added to `include/ps1ptr.h`: it moves no PS1 byte, `make check` is the proof),
`src/pc/datatest/` (`make pc-test`) and `src/pc/datacheck/` with `tools/pc/data_check.py` (`make pc-data`).

**The loader.** `pc_data_load_disc(name, lba, size, ...)` reads the archive from the disc image through the CD HLE (`pc_cd_hle_read`: the libcd
calls over the drive model, as `pc_cdcheck` does; the LBA and size come from the caller, the wrapper takes them from `extract/us/disc.xml`
and the extracted files; the game's own file table in `ps1ram` is not used), `pc_data_load_bytes` the same from memory. It steps the 0x800-byte
headers with `mmlarc.py`'s stride rule (types 4, 9, 10 one sector; type 1 one fewer than declared unless the param is 0xFFFFFFFF; else the declared
count), stops at the 0xFFFFFFFF sentinel, and copies each type-0 chunk's `size` bytes (not the sector-rounded payload) verbatim to its load address
in `ps1ram`. It fails loudly (message, non-zero return, nothing left to free) on: a truncated header, a path without NUL, a stride of 0 or less, a
chunk that overruns the archive, bytes after the sentinel, a `size` above the payload, a load address outside KSEG0 or a chunk that does not fit the
2 MiB image. Overlapping type-0 chunks are recorded (not fatal) and reported as `datawalk.py`'s finding `<archive>: type-0 chunks A and B overlap in
RAM`. Each type-0 chunk carries the SHA-1 of the bytes read. Chunks of the other types are stepped over by the stride rule only: they are not
copied into `ps1ram`, hashed or checked, so how the game loads or dispatches them (for instance as GPU or SPU transfers) is outside this test's evidence.

**Differences from `datawalk.py`, all stricter.** A load address that is not 4-aligned is refused (the Python tolerates it; the C accesses
typed words), a `size` above the payload is refused (the Python would shrink its array), and an EBD chunk shorter than its count word is a
finding (the Python raises). None occurs in the 205 archives. Where chunks overlap the C walks read the image (the later chunk's bytes), the
Python reads each chunk's own data: only a finding-bearing archive can differ, and none does.

**The walks.** All seven (IDX, EBD, HED, HD2, STG, MDT, PBD), each rule for rule as the Python, with the same finding texts and in the
same order (overlaps first, then the walks', repeats dropped), the same node-type names (sorted), the same line format and last line.
Every pointer is a `u32` field of a typed record followed with `PS1_P(T, v)` (C1); the EBD and PBD interval closures read words through
`PS1_P(const u32, ...)`. `ps1_to_host` aborts on an address outside RAM, so a pointer the walk follows without its range check is loud.

**The test (`pc_datatest`, `make pc-test`).** No game data. Archives built from a formula in the shape of `tests/test_datawalk.py`'s: header
stepping and the stride rule, every loader failure above, a small chunk below another (the rounded payload must not overwrite its neighbour), an
overlap, the base archive's six walk lines and checksums, and one case per finding of the decoders (off-grid, not in an STG chunk, a sublist
past the chunk, a key mismatch, a missing terminator, a count past the chunk, a null p0, a cycle in EBD...). The expected values were derived from the
formats and checked against `datawalk.py` on the same bytes: `pc_datatest DIR` writes every archive the walk cases build and
`tests/test_data_check.py` runs `pc_datacheck` and `datawalk.py` on each and compares line for line. One line `pc-datatest: PASS (143 checks)`.

**Exit test 6, `make pc-data`** (`tools/pc/data_check.py`, `build/pc/pc_datacheck`; needs `make extract` and `make` (`configure_pc.py` reads `build/us/main.elf` and the unit settings); never part of `make`, `make check`,
`make pc-test` or `tools/ci_local.sh`). For `disks/us/MML.cue` and `build/us/MML.cue` (when present) the program reads archives from the image and the
wrapper compares with `datawalk.py` on the extracted files, three runs per image: the stage archive **ST02.BIN** (IDX, EBD, HED, STG and MDT chunks;
5 walk lines), all 205 archives with `--all` (IDX and EBD: 157 archives, 173 walks, `all-fnv1a32=0x5F5FB992`, also the recorded value) and all 205
with all seven walks (179 archives with a walked chunk, 388 walks, `0xB83E8393`, HD2 and PBD included); per archive `MATCH`, or `DIFF <archive>: only in C:
.../only in Python: ...`. Each type-0 chunk the C loaded (568 across the 205 archives) is also checked against the extracted archive (kind, load address, size, SHA-1 of the bytes), and the
program checks that `ps1ram` holds those bytes, so "verbatim" is the image's bytes and not only the program's say-so. Negative runs, each of which must
be caught: a bad pointer planted after the load (`--poke`) into IDX record 0 (off every grid) and into EBD record 0's p0 (null), a reached EBD node read through a wrong translation (`--skew-reached 0`: the closure reads every reached node's words 4 bytes off
its `PS1_P` address; the walk must differ) and a wrong expected checksum. The archive extent is computed without wrapping (a size above 0xFFFFF800 is
refused, not rounded to zero sectors), numeric command-line values are range-checked before narrowing, and a `--poke` must be an aligned whole word of a
loaded chunk (null and end-of-image are setup errors, exit 2); a timed-out Python reference is a `FAIL` line. Output under `build/pc/data/` only (the same rules as `make pc-cd`: an outside or symlinked `--out`/`--program` is exit 2, the log opened
no-follow with a single link); last line `pc-data: PASS (...)`/`FAIL (...)`; exit 0 / 1 / 2. About 6 s; the program takes under 1 s per run
(sanitizer build, `-fsanitize=address,undefined`: clean, no leaks). The program's own exit is 1 on a finding, so a stage archive with one cannot pass.

**What it certifies.** The reproduction contract of "The walk tool and the checksum": a C walk over chunks loaded verbatim into `ps1ram` visits the same
node sets (counts and checksums) and finds the same things as the Python walk, with every pointer followed through `PS1_P`. It does not certify that a
visited word is a pointer (the census class does), and the EBD/PBD sets are interval closures, not decodes. Consumer code will reuse `include/stagedata.h`'s
types; the walk logic stays in `src/pc/data/`.

### Open (not blocking)

- **Not done:** the STG record arrays (tier 2b) and the pair-target region, the meaning of IDX a-d, the sublist `type`/tag
  fields, the EBD kinds and interior, the PBD node meanings, the BIN section split beyond head/data (stage overlays only), the
  main-function consumers beyond the addresses named above (access patterns were read, not traced), a Redux trace, a MSG walk.
- **Uncertain:** the 83 words of the overlays' `.data` that name the middle of a main function (not an entry) and 17
  unaligned ones may be constants, not references; the unaligned MDT `run` alignment (halfword) is measured, its use is not;
  the 5-bit sublist pair count (`ST05` needs 5 bits; max seen 19); the decoy of the callback scan is a chance proxy, not a
  proof of the chance level (it does not separate the tagged and kuseg forms).
- **Decision needed:** none. (The r1 note about the checksum contract is resolved above: a walk checksum is a reproduction
  contract, not evidence of pointer status.)

## The self-test

`build/pc/pc_selftest` (`src/pc/selftest/selftest.c`) checks: the round trips and range errors of both translation
functions (the error path through the hook, and the default `abort()` in a forked child with the message on stderr); that
`Game_stage` and `D_800C3560` (two symbols from `syms.ld`) are at `ps1ram` plus their PS1 offset and `PS1_P`/`PS1_A`
agree with them; that a `PRIM_BUF` lands in the arena behind `ps1ram` and the arena is within 16 MiB; and that SDL3 is
linked and `SDL_Init` works headless (SDL's `dummy` video and audio drivers, no window). The test program must not define
a game data symbol (it is not an input of `gen_syms.py`).

## Sanitizers

M6 exit criterion: every test and check program is clean under ASan+UBSan (r3 section D (4)). `make pc-san` builds them in their own tree,
`make pc-san-test` runs them (`tools/pc/san_test.py`; ~30 s after the build, the build ~6 s from scratch with SDL3 present).

**Flags** (`configure_pc.py --sanitize`, default build dir `build/pc-san`; the unit's flags are otherwise those of `build/pc`):
compile `-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -U_FORTIFY_SOURCE`, link
`-fsanitize=address,undefined -fno-sanitize-recover=undefined`, still `-O2 -g`. A UBSan report stops the program (nonzero exit); leak
detection is on (`ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1`, `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`,
set by `san_test.py`; an existing value wins). Choices, each measured:

- **SDL3 is not instrumented and not rebuilt**: the sanitizer tree links `build/pc/sdl3/install` (its ninja file carries the same SDL3 edge
  pointing there, so `make pc-san` builds it when `make pc` has not).
- **`-fno-common` for the runtime and the test programs** (the game objects keep `-fcommon`, the PS1 compilers' model): ASan does not
  instrument a common symbol, and `g_scratch` is a tentative definition; without it an overrun of the scratchpad is not reported.
- **`-U_FORTIFY_SOURCE`**: Ubuntu's default fortify answers a `memset` overrun with `__memset_chk` before ASan's interceptors see it (a heap overrun
  went unreported); the two do not combine.
- **Alignment is checked** (`-fno-sanitize=alignment` of r3 is not used): no program fires it today. r3 expected m2c-style type-punning, which is
  game code, and no test program runs game code yet (`pc_selftest` links `libgame.a`, nothing is pulled from the archive). When the game runs
  and a PS1-layout access trips the check, that is a finding to look at (an unaligned access is an x86-only accident, a bug on nothing else);
  decide per finding, then, whether a layout fix or a narrow exemption is right.
- **`ps1ram` is not instrumented** (it has an explicit section attribute; measured: an overrun past its end is a plain SEGV, or lands in `.psxprim`, never an ASan
  report). An overrun inside the arena is caught only by `ps1_to_host`'s range checks, the walkers' own checks and the loader's.
- **The game objects are compiled instrumented but nothing runs them yet**: the first test that runs game code extends this section.

**What `san_test.py` runs** (one line per program, last line `pc-san: PASS (...)` / `pc-san: FAIL (...)`; exit 0 / 1 / 2 a tree not built):

1. 12 **negative controls** (`pc_santest CONTROL`, `src/pc/santest/`, built only here): `none` must pass; a heap, a stack, a global and a scratchpad overrun
   and a heap use after free (ASan), a leak (LeakSanitizer), an out-of-bounds index, a shift by the type's width, a division by zero a misaligned load
   (UBSan) and an overrun inside a coroutine (ASan) must each stop with the report they name. A tree that finds nothing proves nothing unless the sanitizers are live in it.
2. `pc_selftest`, `pc_gputest`, `pc_gpusoft`, `pc_gtetest`, `pc_cdtest`, `pc_xatest`, `pc_xaplay --dummy`, `pc_padtest`, `pc_padinput`, `pc_datatest`, `pc_threadtest`, `pc_libgtetest`: exit 0, their own PASS line, no sanitizer text on stderr.
3. `pc_gtetest --replay` on `make pc-gte`'s stream (seed 1, 60,000 vectors, 11.7 million operations; `--gte-count N` for fewer; written under `build/pc-san/gte/`), whose
   output must equal the normal build's replay byte for byte (when `build/pc/pc_gtetest` exists).
4. `pc-cd`, `pc-xa`, `pc-data` and `pc-gtelib` through their wrappers (`--program build/pc-san/<program> --out build/pc-san/<dir> --no-build`) on the sanitized
   programs and the disc image(s); skipped, loudly and in the last line, without `disks/us/MML.cue` and `extract/us/disc.xml` (`--no-disc` skips on purpose).
   The check programs' stderr goes to the wrappers' logs (`cdcheck.log`, `xacheck.log`, `datacheck.log`, `gtelib.log`), not to their own output, so `san_test.py` scans those
   logs for sanitizer reports (a CD negative run can end with a leak report and still exit with the code the wrapper expects: the verdict would be a PASS).
   `cd_check.py` takes the `syms.ld` and `build.ninja` beside the selected `--program`, so the sanitizer tree needs no `build/pc` output.

**Run discipline.** Before anything runs, every output directory (`gte`, `cdtest-work`, `xatest-work`, `padtest-work`, and `cd`, `xa`, `data` for the wrappers) under
the build directory is checked and emptied: a symbolic link among its components or inside it, a file with another hard link, or a path outside `build/` is a
setup error (exit 2, nothing written; the same rule as the other wrappers). Each program runs in a process group of its own, stopped as a whole (SIGINT, SIGKILL
5 s later) on a timeout and when SIGINT/SIGTERM/SIGHUP reaches the runner (exit 128+signal), so a wrapper's child never outlives it; `ci_local.sh` kills its step's
group, which reaches the runner, and the runner forwards it. `ci_local.sh` follows its TERM with a KILL of that group 2 s later, and the programs' sessions are not in it,
so after a signal the group's SIGKILL deadline is 0.75 s (`SIGNAL_GRACE`, `stop_group`), also when the signal arrives during a timeout's longer grace and when a child
ignores SIGINT: the detached group is gone before ci_local's KILL can end the runner. `tests/test_san_test.py` replays that sequence (TERM, 2 s, KILL, production timing,
an INT-ignoring child). A SIGKILL of the runner itself cannot be forwarded.

**Result (M6 task 12): no finding in any program.** The one thing the sanitizer tree changed was the compiler's `-Wclobbered` analysis of
`src/pc/cdcheck/cdcheck.c` (setjmp/longjmp): the setjmp part now lives in a helper with `volatile` locals. `-Wextra` already contains `-Wclobbered`
and the runtime and the programs build with `-Wall -Wextra -Werror`, so the normal build needs nothing added; the sanitizer tree is the stricter detector.

## Ordering tables

The 24-bit link of a `P_TAG` (`u32 addr:24; u32 len:8`, 4 bytes on both platforms: no primitive changes size) is the
physical address of the next tag on the PS1 and, on the PC, its **byte offset into the arena** (`g_arena`, above). `ps1ram`
is at offset 0, so a link to an object in `ps1ram` is its PS1 physical address on both; a `PRIM_BUF` buffer sits at or past
offset `PS1_RAM_SIZE`. `PSX_OT_END` (0xFFFFFF) ends a chain; the constants `PSX_TAG_ADDR_MASK`, `PSX_TAG_LEN_SHIFT`,
`PSX_OT_END` live in `include/psyq/libgpu.h` (the one place the lint lets the literals appear; `src/pc/` is lint-read too, so
the walker uses the names).

`include/psyq/libgpu.h` (both platforms; convention C6, game code touches links only through these):

| Macro | PS1 | PC |
|---|---|---|
| `getaddr(p)`, `setaddr(p, v)`, `getlen`, `setlen` | the raw bitfields | the same |
| `getcode(p)`, `setcode(p, c)` | byte 7 of the primitive: the command byte (top byte of the word after the tag) | the same |
| `isendprim(p)`, `termPrim(p)` | link == / := `PSX_OT_END` | the same |
| `nextPrim(p)` | `(void *)(getaddr(p) \| PS1_KSEG0_BASE)` | `g_arena + getaddr(p)` |
| `addPrim(ot, p)` | `setaddr(p, getaddr(ot)), setaddr(ot, p)` (classic; LOGO's was this) | the offset of `p` (`PS1_ARENA_OFF`, fatal outside the arena) instead of `p` |
| `addPrims(ot, p0, p1)`, `catPrim(p0, p1)` | classic, pointers as links | the same with `PS1_ARENA_OFF` |

`setaddr(p, v)` takes the raw link value: a link to an *object* is made with `addPrim`/`addPrims`/`catPrim` (a pointer
given to `setaddr` is a PS1-only form). The macros are parenthesized comma expressions; on the PS1 they preprocess to the
code LOGO had (`make check` is the proof, `tests/test_pc_gpu.py` checks the macro bodies).

**HLE** (`src/pc/psyq/libgpu.c`, in `libpcrt.a`): `ClearOTag(ot, n)` is **forward**: `ot[i]` links to `ot[i + 1]`, `ot[n - 1]`
is the terminator, drawn from `ot`; it returns `&ot[n - 1]`. `ClearOTagR(ot, n)` is **reverse**: `ot[i]` links to `ot[i - 1]`,
`ot[0]` is the terminator, drawn from `ot + n - 1` (what the GPU-OTC DMA channel writes); it returns `ot`. All entries get
length 0. **Measured against the original library in PCSX-Redux** ("Measured record", below; `b4d861f`'s "unverified choice" is
settled): the original `ClearOTag` is forward with `ot[i]` linking to `ot[i + 1]`, and `ClearOTagR` is DMA channel 6
(MADR = `ot + 4(n - 1)`, BCR = n, CHCR 11000002h) with `ot[i]` linking to `ot[i - 1]`. In both the last entry links not to the
end marker but to a 5-word terminator the library owns in RAM (a tag with length 4 and the end link, then four zero words), so
the GPU receives four GP0 NOPs more than here. The HLE keeps the end link inline (no library-owned object to point at) and
`gpu_soft` treats the NOPs as nothing, so the VRAM is the same; this is a **documented difference**, not a bug. An `ot` that
is not a 4-aligned range of `n >= 1` words inside the arena is `ps1_fatal`. `DrawOTag(ot)` sends GP1(04h, 2) (DMA direction:
CPU to GPU) and calls the walker. The original returns 0 when idle (1, 2, ... when it queued the list behind a running
transfer); the HLE keeps a `void` interface because no current caller reads the result (see "Documented differences").

**Walker** (`src/pc/gpu/gpu_classic.c`, `gpu_classic.h`): `gpu_walk_ot(ot)` follows `g_arena + (tag & PSX_TAG_ADDR_MASK)` from the
tag `ot` points at until `PSX_OT_END`; a tag of length 0 (an ordering-table entry) is skipped, any other hands the
`len` words after its tag to the **sink** `void sink(const u32 *words, u32 count, void *user)` (`words[0]` is the GPU command
word; the pointer is into the arena and valid during the call), in chain order, and the call returns the number of primitives
delivered. `gpu_set_prim_sink(sink, user)` installs a sink (NULL: the default, which counts and drops; the counters are
`gpu_default_sink_stats` / `_reset`); it returns the previous one. The software GPU installs itself there (`gpu_soft_install`, below). Fatal
(`ps1_fatal`, naming the tag's arena offset): an `ot` outside the arena or misaligned, a link at or past the arena end or not
4-aligned, a primitive whose words run past the arena, a chain with more tags than the arena has words (a cycle).

**The GPU test** (`build/pc/pc_gputest`, `src/pc/gputest/gputest.c`): the `P_TAG` bitfield against the walker's mask and shift;
`ClearOTag`/`ClearOTagR` chains; `addPrim`, `addPrims`, `catPrim`, `termPrim`, `isendprim` in tables in a `PRIM_BUF` buffer and
in `ps1ram`, primitives in either (all four combinations, and chains that cross between them); walk order and delivered
words; `DrawOTag` into the default and an installed sink; every fatal path through the fatal hook.

## Game ordering tables and primitive buffers

Where the game's own ordering tables (OT) and primitive buffers live, how big they are and when they are live (M6 task 7,
rounds `pcot r1` and `r2`). Tags: **[M]** measured: PCSX-Redux through `tools/pc/redux_otmap.py` (below), or a read of the built
ELF's data; **[S]** read from the code statically (objdump of the built ELFs, or the C source for LOGO; no execution);
**[A]** inferred, not decided by evidence (the assumption is stated where it is used). A base address read from a table is [M]; a
capacity or an end address derived from it is [A] unless a bound in the code gives it. Only addresses, sizes, counts and names
appear here.

**Scope of every measured claim.** One run: the boot smoke plays the first stage by itself (no input after the title and New Game
menu taps), `--frames 1200` (and `--frames 1800` where said). It says what happened in those frames, not what the game can do:
the other 30 stages, the SHL arm-weapon overlays and the SUPPORT overlay (pause menu) were not reached.

**Answer.** Every OT and primitive buffer the game uses today sits at a fixed PS1 address inside `ps1ram` (`.data`/`.bss`, or the
stage/support RAM window above the stage data), so `.psxprim` needs **nothing** today. The extents are small (below). Two earlier
pointers were wrong: `0x801F2000` and `0x8015BC00` are **not** OT or primitive buffers (below).

### The measurement tool

`.venv/bin/python tools/pc/redux_otmap.py [--frames N] [--timeout S] [--out DIR]` (needs `make disc` and `make redux`; `CLAUDE.md`
has the command row): the boot smoke (`redux/boot_smoke.lua`: title, New Game menu, first stage, `--frames` live frames, headless,
interpreter, `nice -n 10`, own process group, timeout) with `redux/otmap_probe.lua` loaded through `MML_SMOKE_PROBE`. The probe is
passive: Exec breakpoints on `ClearOTag`, `ClearOTagR`, `AddPrim`, `DrawOTag`, `PutDrawEnv`, `PutDispEnv` (addresses from the ELF,
never literals), and at each `DrawOTag` it walks the 24-bit chain the GPU would walk. It records per phase (smoke state / word at
`0x80100000` / `Game_stage`) the distinct argument tuples, the 4 KiB pages the OT entries and primitives lie in, the address and length
of every primitive linked from below `0x80100000` (main's own data), tags, primitives and primitive bytes per frame, which OT each
of the eight small-OT slots links to, and the primitive write pointer (scratchpad `0x1F800070`) per buffer mode and double-buffer
index. Memory contents are never logged. The raw log goes to `build/pc/otmap/otmap.log`; a run counts only if the probe finished
cleanly (`docs/emulator.md`, "OT map probe").

The numbers in this section are two runs of the committed command, nothing else (no hand-driven input):

- `redux_otmap.py --frames 1200` (default, ~60 s): smoke PASS, title f1805, menu f2316, stage f2368. 4 phases carry frames: LOGO 141
  drawn frames, MENU 255, STAGE 23, LIVE 594 (a drawn frame is a `DrawOTag`; the game draws about every other vsync).
- `redux_otmap.py --frames 1800 --out build/pc/otmap-1800` (~70 s): the same, 894 LIVE frames; quoted only where it differs.

Pure-Python parts: `tests/test_redux_otmap.py`.

### Entry points and per-call-site buffers ([S] unless noted)

| Library function | Main call sites | Overlays | LOGO |
|---|---|---|---|
| `AddPrim` | 18, in 7 functions | none (open-coded) | none (open-coded `addPrim`) |
| `ClearOTagR` | 7, in 3 functions | none | none |
| `ClearOTag` | 0 | none | 2 |
| `DrawOTag` | 2, both in the frame loops | none | 1 |
| `PutDrawEnv` / `PutDispEnv` | 2 / 2 | none | 1 / 2 |
| `DrawSync` | 3 | none | 3 |
| `AddPrims`, `DrawPrim` | 0 | none | none |

**`AddPrim`, all 18 sites.** The primitive (`a1`) is the bump pointer in scratchpad `0x1F800070` in every one (loaded at the top of the
function, stored back at the end). The OT entry (`a0`) is a literal-based address, never an argument of the caller:

| Function | Sites | `a0` derived as | Target OT |
|---|---|---|---|
| `func_80013FB8` | 1 | `0x800A4F50` + (scratch byte `0x1F800000` << 14) | **big OT**, entry 132 (byte `0x210`) of the current buffer |
| `func_80013FB8` | 3 | `D_80098934` (the display-state pointer) + `0x8C` | small OT entry 7 (the head) |
| `func_80013FB8` | 2 | `D_80098934` + `0x88` | small OT entry 6 |
| `func_80014394` | 2 | `D_80098934` + `0x78` | small OT entry 2 |
| `func_8001456C` | 5 | `D_80098934` + `0x78` | small OT entry 2 |
| `func_80016DAC` | 1 | `D_80098934` + `0x78` | small OT entry 2 |
| `func_80016E90` | 2 | `D_80098934` + `0x74` | small OT entry 1 |
| `func_800627D8`, `func_80062880` | 1 + 1 | `D_80098934` + `0x78` | small OT entry 2 |

(Small-OT entry *i* is at display state + `0x70` + 4*i*.) Measured: the library `AddPrim` was met only in the MENU and STAGE phases
(48 + 10 and 170 calls), none in LIVE: the stage code links with open-coded math. **`ClearOTagR`, all 7 sites:** `func_80011C90`
(the frame loop) clears the small OT (`D_80098934` + `0x70`, n = 8), the big OT (`0x800A4D40` + (scratch byte << 14), n = 4096) and both
512-entry tables (`0x8009BF88` and `0x8009AE48` + (scratch byte << 11), n = 512); `func_8001246C` (the alternate loop) the small and
big OT; `func_8001215C` a small OT passed in `a0` (+ `0x70`, n = 8). **`DrawOTag`:** `func_80011C90` and `func_8001246C`, both
`D_80098934` + `0x8C`. Alternate loop `func_8001246C` has no direct `jal` caller and was never entered in the measured run.

**The 44 overlays never call the library**: they link primitives into the display state's small OT by open-coded link math (mask
`0x00FFFFFF` / `0xFF000000`), taking the primitive pointer from scratchpad `0x70` and the display state from `D_80098934`.
Library functions are linked objects, not game code; every game function named here is still `INCLUDE_ASM` except `func_8005E9F8` (C).

### Ordering tables

| OT | Base | Entries | Order | Buffering | Cleared by | Drawn / linked by | Tag |
|---|---|---|---|---|---|---|---|
| **Small OT** in the display state | `D_80098934` + `0x70` (`0x800C0CB8`, `0x800C0D48`) | 8 | reverse | double (two states of `0x90` bytes at `0x800C0C48`, `0x800C0CD8`; index = scratch byte `0x1F800000`) | `func_80011C90` each frame | `DrawOTag(db + 0x8C)` (the head, entry 7: `0x800C0D64`, `0x800C0CD4`); `AddPrim` links into entries 1, 2, 6, 7 (table above), open-coded math into every entry but 5 | [M][S] |
| **Big OT** | `0x800A4D40` + idx x `0x4000` (to `0x800ACD40`, `.bss`) | 4096 | reverse | double | `func_80011C90` (`ClearOTagR(base, 4096)`), base also kept in scratch `0x1F80003C` | never drawn directly: its head is linked into small-OT entry 4 by open-coded math (`func_800137D4`, `func_80015DB4`); `AddPrim` also links into its entry 132 (`func_80013FB8`); other tables are spliced into it (next row) | [M][S] |
| **512-entry OTs** (4) | `0x8009BF88` and `0x8009AE48` (idx 0), `0x8009C788` and `0x8009B648` (idx 1), `0x800` bytes each | 512 | reverse | double | `func_80011C90` | spliced into the big OT by `func_80027F78`, filled by `func_80027BE0`/`func_80027D94` (flow below) | [S]; **absent from the drawn chain in the measured run** [M] |
| Small OT 8 entries, LOGO | `D_8005B5A8` (`.bss`, two states of `0x90` = `0x120`) | 8 | forward (`ClearOTag(buf + 0x70, 8)`) | double | `func_800107E8`, `func_80010AC4` | `DrawOTag(buf + 0x70)`; LOGO links its polygons into entry 0 | [S] |

**Consumer flow of the 512-entry OTs ([S]).** `func_80027678` (a per-frame routine that also reads `VSync` around five other
routines, apparently a timing harness) does nothing if `D_80098824` (a four-byte word of main's data) is non-zero. Otherwise, for two work records (`Player_work`,
`0x800B51B0`, and the record at `0x800B57A4`, `0x5F4` bytes after it), when `(byte +0) & (byte +6) & 2` it calls
`func_80027F78(record, table)` with table = `0x8009BF88` (record 1) or `0x8009AE48` (record 2) + (scratch byte << 11), and if that
returns non-zero `func_8002786C(record, table)`.

- `func_80027F78` runs the record's position through the GTE with the scratchpad matrix (`0x1F800008`), derives a depth, and returns 0
  if it is beyond the limit in scratch `0x1F800006`. Otherwise it stores the depth base in the gp-relative word at gp + `0xCEC`
  (`3308(gp)`) and **splices the table into the big OT**: for a run of entries it re-points big-OT entry (`0x800A4D40` + (scratch byte
  << 14) + 4k) at the table's entry and gives the table entry the big-OT entry's old link (open-coded `0x00FFFFFF`/`0xFF000000` math).
- `func_8002786C(record, table)` walks the record's model lists and, per list, calls `func_80027BE0` (tag length 7; a count byte at
  +0 and the block pointer at +4 of the list entry) and `func_80027D94` (tag length 9; count at +1, pointer at +8) with `a1 = table`.
  Each polygon is one record of the block: `0x44` bytes (two `0x20`-byte primitive slots, one per double-buffer index, and a 4-byte
  vertex-index word) or `0x54` bytes (two `0x28` slots and the word). The function builds the primitive in the slot of the current
  index and links it into **table entry (depth - 3308(gp))** by open-coded math. So these primitives live in the object's own data,
  **not in the bump-pointer buffers**.

Conditional linkage: the splice and the fills happen only when the guard on the record's flag bytes holds and the depth is in range.
In the measured run no OT tag lay in the four tables and no primitive lay in a model block: they are **absent from the drawn
chains** [M, this run only]. Whether the `D_80098824` guard held, whether `func_80027678` and its callees ran at all, and whether
`func_80027F78` rejected the object on depth after the guard passed is **unknown**: the probe samples neither the guard word nor
these function entries. Whether any stage or state uses the path is open. A native replacement must keep
the four tables (`0x2000` bytes) and the model-block primitives `ps1ram`-backed while this path exists.

**Measured chain per frame (maximum over the run, `--frames 1200`):** LOGO 10 tags (8 OT entries, 2 primitives); MENU 4812 tags
(4104 OT entries, 708 primitives, 27,960 primitive bytes); STAGE (23 frames) 4817 tags, 713 primitives, 28,156 bytes; LIVE (594
frames) 4817 tags, 713 primitives, 27,348 bytes. The 1800-frame run: LIVE (894 frames) 4825 tags, 721 primitives, 27,620 bytes.
4104 = 4096 + 8 is the walk of the whole big OT **in the frames that link it**: small-OT slot 4 pointed at the big OT in 466 of the
594 LIVE frames, 103 of 255 MENU frames and 16 of 23 STAGE frames (766 of 894 LIVE frames in the 1800-frame run); in the other
frames the big OT was not linked and the chain is shorter.

Small-OT slot census (LIVE, 594 frames): slot 0 -> the library's terminator; slot 1 -> primitive buffer 390 / small OT 55 / other 149;
slot 2 -> small OT 526 / other 56 / prim buffer 12; slot 3 -> primitive buffer 537 / small OT 57; slot 4 -> big OT 466 / small OT 128;
slots 5 to 7 -> small OT. Which subsystem owns which slot is open; the reverse OT draws entry 7 first.

### Primitive buffers

Frame buffers (bump allocator). **Bases** come from `Buf_table` (`D_800806EC`, 3 rows x 2 words, `Buf_mode` = `D_80098864` picks the
row, the scratch byte `0x1F800000` the column) and are [M] data. A **capacity** is an **[A]** unless said otherwise: the table holds
only bases, and no bounds check was found [S] (no comparison against any `0x801Cxxxx`..`0x801Fxxxx` limit in main). The endpoints
below are the next base in the same row, or base + `0x20000` for the last column (the assumption: the table's spans are the
intended capacities).

| Buffer | Base [M] | Endpoint / capacity [A] | Observed [M] |
|---|---|---|---|
| Mode 0, index 0 | `0x801B8000` (row 0) | `0x801D8000` / `0x20000` (= the next base) | write pointer up to `0x801BEE1C`: 28,188 bytes (STAGE; 27,692 in the 1800-frame LIVE) |
| Mode 0, index 1 | `0x801D8000` (row 0) | `0x801F8000` / `0x20000` (= base + the index-0 span) | up to `0x801DEDF4`: 28,148 bytes |
| Mode 1, index 0 | `0x801B8000` (row 1) | `0x801C5000` / `0xD000` (= the next base) | pointer never moved: 0 bytes in the 64 mode-1 frames (57 LIVE, 7 STAGE) |
| Mode 1, index 1 | `0x801C5000` (row 1) | `0x801D8000` / `0x13000` (the assumption: the buffer ends where the SUPPORT code is loaded, which is also where the table's first row puts index 1) | 0 bytes in the same frames |
| Mode 2 (row 2) | `0x801B8000`, `0x801C8000` | `0x801C8000` / `0x10000` for index 0 (the next base) | unreachable: all 7 static stores to `Buf_mode` write 0 or 1 [S] |
| Debug loop `func_8001246C` | `0x801B8000` + idx x `0x20000` (as mode 0) | | not entered |

Use is about 22% of a `0x20000` buffer at most (28 KB); no frame came near an assumed end.

Static and per-object primitives (not in the frame buffers). The probe's `static` lines list every primitive linked from below
`0x80100000`, exactly; all of it is main's `.data`/`.bss`, `ps1ram`-backed:

| Object (ELF extent) | Primitives (length words after the tag) | Seen | Producers [S] | Tag |
|---|---|---|---|---|
| `D_800977D4` (`0x14`, `.data`) | one, 4 words: the library's `ClearOTagR` terminator | every phase | `ClearOTag`/`ClearOTagR` (library) | [M][S] |
| `D_80098160` (`0x18`, first object of `.bss`) | two, 2 words at +0 and +`0xC` (draw-mode packets, one per buffer index [A]) | STAGE (7 frames), LIVE (56 of 594 frames): the two packets `0x80098160`/`0x8009816C` are met 28 times each in LIVE (one per buffer slot, so 56 frames together) | linked by open-coded math in `func_80018850`, `func_80018BB8`, `func_80019210` (into small-OT entry 2) and `func_800194C4` | [M][S] |
| `D_80098178` (`0x20`) | two, 3 words at +0 and +`0x10` (16-byte rectangles [A]) | same frames as `D_80098160` (`0x80098178`/`0x80098188`: 28 each in LIVE, 56 frames together) | `func_800194C4` only (the only function that names its address) | [M][S] |
| `D_80098A10` (`0x18`) and `D_80098A28` (`0x20` by use; the ELF symbol is 4 bytes) | two draw-mode packets (+0, +`0xC`) and two 3-word primitives (+0, +`0x10`) | MENU (150 of 255 frames), STAGE (9 of 23), LIVE (149 of 594): per buffer slot 76/74, 4/5 and 75/74 (`0x80098A10`/`0x80098A1C`; `0x80098A28`/`0x80098A38` the same) | `func_8001326C`, `func_80017B24`, `func_80017C30` | [M][S] |
| `D_800991D8` (`0x900`, ELF extent) | two banks of 32 records of `0x24` bytes (tag length 8), bank stride `0x480`, bank = the scratch byte `0x1F800000` | **not seen**: no primitive of it in any drawn chain of the measured run | `func_80018850` and `func_80018BB8` (initialise the 2 x 32 records and link the selected bank into small-OT entry 2); `func_80019210` (the first two records of each bank) | [S]; not-drawn [M] |
| model polygon blocks (512-OT path) | 2 slots per record: `0x20` bytes (tag length 7) or `0x28` (length 9), record stride `0x44` / `0x54` | **not seen** in the measured run | `func_80027BE0`, `func_80027D94` | [S] |

The counts above are *chain encounters* (the probe's `static` lines: one per primitive per chain walk), so a packet pair that is
selected by the buffer index is met in disjoint frames and its two addresses add up; each frame is counted once. The remaining
stage-code primitives (all 44 overlays link open-coded) were seen only through the chain's page ranges: none lay outside
the frame buffers and the objects above in the measured run.

LOGO (LOGO.EXE only; skipped on the PC, so never part of a native allocation; read from `src/logo/main.c` [S]):

| Object | Layout | Extent | Linked into |
|---|---|---|---|
| `D_80059C78` (LOGO's data) | 2 banks (selected by scratch byte `0x1F800000`) of 80 `LogoPoly` (`0x14` bytes), stride `0x640` | `0xC80` | OT entry 0 of the current state, by `func_80011F88` |
| `D_8005A8F8` | 2 banks of five 12-byte packets, stride `0x3C` | `0x78` | the same |
| `D_8005A970` | `LogoPoly[2]` | `0x28` | `func_80012300`'s `addPrim` (`src/logo/main.c:806`, entry 0) |
| `D_80059B40` | `LogoDrMode[2]` (12 bytes each) | `0x18` | the same (`:807`) |
| `D_8005B5A8` | two `LogoBuf` states (DISPENV, DRAWENV, 8-entry forward OT at +0x70) | `0x120` | `ClearOTag`/`DrawOTag` |

All of LOGO's buffers are at fixed addresses of LOGO's own image and bss; none would be natively defined (LOGO is not ported).

The **allocator** is a bump pointer: scratchpad `0x1F800070` is set at the top of the frame to `Buf_table[mode * 2 + idx]` and each
primitive writer reads it, stores its primitive there and advances it (the 48 main functions and 27 overlay functions that name
scratch `0x70`). Because the capacities are [A], the extents above are table spans, not enforced limits.

Mode 1 is entered for some frames of a stage (set by `func_800180D4` / `func_800181D4`, cleared by `func_800182D4` [S]; 57 of the 594
LIVE frames here [M]) and the pointer does not move in it, which fits a fade or transition where no primitive is added; that is an
interpretation [A].

### Reconciliation with the disc chunks

The only disc chunks that load into `0x801B8000`..`0x801F8000` belong to the SUPPORT-state archives and `SUB_KEY`/`SUB_WPN` [M, a
walk of all 205 archives with `tools/mmlarc.py`]; every stage-range chunk ends at or below `0x801B5000`. "Header size" is the chunk
header's own size field (the bytes loaded); "span" is the sector-rounded distance to the next chunk (`sectors - 1` sectors of
`0x800`), which is only padding beyond the header size.

| Load address | Header size [M] | Span | Kind | Archives |
|---|---|---|---|---|
| `0x801D8000` | `0x42AC` | `0x4800` | BIN (the SUPPORT overlay code) | `SUPPORT.BIN`, `SUPPORT2.BIN` |
| `0x801E4000` | `0x66D3` | `0x6800` | MSG | `SUPPORT.BIN`, `SUPPORT2.BIN` |
| `0x801F2000` | `0x3480` | `0x3800` | EBD | `SUPPORT.BIN`, `SUPPORT2.BIN` |
| `0x801F2000` | `0x38C7` | `0x4000` | MSG | `SUB_KEY.BIN`, `SUB_WPN.BIN` |
| `0x801F6000` | `0x0EF4` | `0x1000` | STG | `SUPPORT.BIN`, `SUPPORT2.BIN` |

The loaded bytes of the SUPPORT set end at `0x801F6EF4`. Mode 0, index 1 starts at `0x801D8000`, the SUPPORT code's load address, so
**if SUPPORT is resident, the first `0x42AC` bytes of every mode-0 index-1 buffer overlap its code** [M bases, S]: the measured
index-1 pointer reached 28 KB, so a frame in that mode would overwrite the code, the MSG (from `0x801E4000`, `0x66D3` bytes) is
reached only above 49 KB (an [A] extrapolation: there is no bound). Mode 1 puts index 1 at `0x801C5000`, below the SUPPORT code, and
the span `0x801C5000`..`0x801D8000` (`0x13000`) fits exactly under it. That is the likely purpose of mode 1 [A]: switch the prim buffers
out of SUPPORT's way. Whether SUPPORT was resident during the 64 mode-1 frames seen was **not measured**: nothing sampled RAM at
`0x801D8000`, and the driver does not open the pause menu (it gives no input in the stage). So mode 1 may also be a fade state;
neither reading is decided.

**Corrections.** `0x801F2000` is a *chunk load address* (SUPPORT's EBD, `SUB_KEY`/`SUB_WPN`'s MSG), passed as a data pointer
(`a1`) to the sound/sequence starter `func_8005382C` by the `func_8005ED9C` family and to `func_8002FA38` by `func_8002FA10`;
no primitive of any chain walk lay there [M]. `0x8015BC00` and `0x8015BD00` are flag bitmaps just below the IDX chunk at
`0x8015C000` (`func_800177CC` zero-fills `0x8015BC00`..`0x8015BFFC`; `func_8001782C` clears bits in `0x8015BD00`), not OT or primitive
buffers [S]. A cluster of constants `0x801F8000`..`0x801FFF80` in main (`func_80012BC4`, `func_80012C80`, `func_80012E10` and
`func_80012E98` to `func_8001319C`) is another work area at the top of RAM; no chain touched it [M]; its identity is open.
`0x801FFF00` in LOGO is the stack hint passed to `LoadExec` (`docs/boot-flow.md`).

### `.psxprim` proposal

1. **Nothing goes into `.psxprim` now.** All of the above is `ps1ram`-backed: a link to any of it is its PS1 physical
   address, which equals the byte offset into the arena (`ps1ram` at offset 0). `D_80098934`, the scratch words and `Buf_table`
   hold fixed addresses in `ps1ram`; the PC build reads them through `PS1_P`/`ps1_to_host` like any other main data.
2. **What must stay `ps1ram`-backed (the data model):** the display states (`0x800C0C48`, 2 x `0x90`), the big OT (2 x `0x4000`), the
   512-entry OTs (4 x `0x800`) and the model primitive blocks they are filled from, both prim buffers, the static packets above
   (`D_800977D4`, `D_80098160`, `D_80098178`, `D_80098A10`, `D_80098A28`: `0x14 + 0x18 + 0x20 + 0x18 + 0x20` bytes of main data, and
   `D_800991D8`, `0x900` bytes, which no measured chain drew but three functions link),
   `Buf_table`/`Buf_mode` and the scratchpad words, as long as any `INCLUDE_ASM` function or overlay reaches them by a literal address
   (all overlays do).
3. **If a later native definition replaces some of them** (when the writers become C and `BUF_PTR()` exists), the sizes of the items
   that this section knows are:

| Item | Size |
|---|---|
| big OT, 2 buffers | `0x8000` |
| 512-entry OTs, 4 | `0x2000` |
| display states, 2 (small OT inside) | `0x120` |
| prim buffers, 2 x `0x20000` (covers modes 0 and 1; the capacity is [A]) | `0x40000` |
| **subtotal of the items listed** | **`0x4A120` (296.3 KiB)** |

   This is **not** an exhaustive migration inventory: it leaves out the static packets above (`0x70` bytes plus the `0x14` terminator, and `D_800991D8`'s `0x900`),
   the model primitive blocks (inside object data, size unknown), the scratchpad words, and every primitive the 44 overlays and
   unreached states could add. It is the size of the buffers whose extents the code and the measurement agree on.
4. **Arena budget (R7).** `ps1ram` is `0x200000` (2 MiB); the tag's 24 bits allow 16 MiB: headroom 14 MiB. A native `.psxprim` of
   296.3 KiB (even doubled, or at the 28 KB use level) is far inside it, and the items left out are small next to the headroom. Nothing
   is near the limit; the `ps1ram`-based buffers and any later native one can coexist.
5. **One constraint for later:** because mode 0 overlaps SUPPORT's chunks on the PS1, a native layout must keep the buffer-mode
   switch (or give each state its own buffers), or the PC must not load SUPPORT chunks into `ps1ram` over live prims.

### Open-coded link math in `INCLUDE_ASM` functions (for R3; nothing converted)

Static scan (linear dataflow over objdump, heuristic: it finds the mask constants and the scratch/display-state words, not every
site). Functions with the `0x00FFFFFF` and `0xFF000000` masks together: main 39 (33 game functions, the rest library: `AddPrim`,
`AddPrims`, `CatPrim`, `ClearOTag`, `DrawOTagEnv`, `trapIntrDMA`), overlays 26 in 14 units, LOGO 8 (2 game functions: `func_80011F88`, `func_80012300`;
the rest library). Of main's 33 game functions 32 are `INCLUDE_ASM`; `func_8005E9F8` is C (already `addPrim`).

- **Main, linking into the small OT through `D_80098934`:** `func_800137D4`, `func_80015DB4` (the big OT's head into entry 4),
  `func_80017B24`, `func_80018534`, `func_80018850`, `func_80018BB8`, `func_800203A8`, `func_80023144`, `func_800272D0`,
  `func_80053B40`, `func_8005ACA8`, `func_8005B5D8`, `func_8005D298`, `func_8005D39C`, `func_8005E144`, `func_8005EAA8`,
  `func_80061A2C`, `func_80061C50`, `func_80061E0C`, `func_80062118`, `func_80062368`, `func_800640F0`, `func_8006430C`, `func_80068120`.
- **Main, 512-entry-OT path:** `func_80027F78` (the splice into the big OT: GTE with the scratch matrix, no `0x3C`/`0x70`),
  `func_80027BE0`, `func_80027D94` (per-polygon link into the table passed in `a1`); `func_8002786C` and `func_80027678` call
  them (flow above).
- **Main, static packets:** `func_80019210`, `func_800194C4` (consumers of `D_80098160`; `func_800194C4` also of `D_80098178`; with
  `func_80018850` and `func_80018BB8` above; all three of those also use `D_800991D8`).
- **Main, link math plus scratch `0x3C`:** `func_80024F30`, `func_8002B644`. **Functions that only name scratch `0x3C` / `0x70` without both masks in the scan** (they may link by another form): `func_80021B14`, `func_8002235C`,
  `func_80023EA8`, `func_80025900`, `func_80026B04`, `func_800289A0`, `func_80029608`, `func_80029C18`, `func_8002A6E8`, `func_8002AEE4`,
  `func_8002C0C4`, `func_8002CBDC`, `func_8002D50C`, `func_8002D9A0`, `func_8002E3D0`, `func_8002D464`, `func_8002D4B8`, `func_8005BCE4`.
- **Main, link math through scratch `0x70` only, or with no recognised buffer word:** `func_80022A94`, `func_8002466C`, `func_8002626C`
  (scratch `0x70`), `func_8003A918`, `func_800441CC` (none).
- **Overlays (all `INCLUDE_ASM`):** st00 `80100614`; st01 `80100A70`; st02 `8010032C`, `8010469C`, `8010592C`; st05 `80102944`; st09
  `801174E0`; st0a `80101BB4`; st0b `80101110`, `80101E90`, `80117F30`; st0e `8010E424`; st11 `801090A8`; st14 `80112868`; st17
  `80114250`, `801189F0`, `80119A78`; st1a `801022DC`, `801025F4`, `80103B9C`, `80107110`, `8012AE60`; st1e `8010320C`; support
  `801D8490`, `801D9C74`, `801DA7DC` (all `func_` + that address).
- **Library calls:** the 18 `AddPrim` sites (table above), 7 `ClearOTagR`, 2 `DrawOTag` already go through the library; on the PC they are
  the HLE.
- Wider scans (not the same functions): mask `0x00FFFFFF` in 88 main functions, 162 overlay functions in 23 units, 21 LOGO functions (mostly
  address masking unrelated to OTs: disc and file offsets, SPU/CD code); `lui 0xFF00`: 48 / 43 in 18 units / 8; scratch `0x70`: 48 / 27 in 14
  units; `D_80098934`: 37 / 26 in 14 units.

### Open questions

1. Prim use in mode 1 and with SUPPORT resident (the pause menu was not reached), other stages, and SHL states: [A] only.
2. Whether the 512-entry-OT path (`func_80027678`) is ever taken: its guard (`D_80098824`, flag bits of the two records), the
   states that set it, and the depth test in `func_80027F78`; its tables and blocks are absent from the drawn chains of the
   measured frames, but nothing sampled the guard or these functions, so whether it ran is unknown.
3. Which subsystem owns which small-OT slot; why slot 0 always links to the library terminator and slots 1/2 sometimes to the prim buffer.
4. The `0x801F8000`..`0x801FFF80` work area at the top of RAM.
5. `func_8001246C` (alternate loop; nothing calls it): debug only, or a mode the smoke does not reach.
6. The real capacity of the frame buffers (no bounds check; the endpoints are [A]) and the size of the model primitive blocks.

## Software GPU

`src/pc/gpu/gpu_soft.{c,h}` (in `libpcrt.a`, not game-facing): a 1024×512 16-bit VRAM (native memory, not in `ps1ram`), the
GP0 command decoder, the GP1 state and a software rasterizer. **Rounds 1 and 2 of task 5** (this section and the next two);
round 3a ("Comparing with PCSX-Redux", below) compares VRAM with PCSX-Redux on synthetic scenes, and task pcfid applies the user's
"hybrid" ruling of 2026-10-02 to the result (below, "What was applied"). Written from psx-spx (the GPU pages: rendering attributes,
polygon/line/rectangle commands, memory transfer commands, other commands, display control, status register, versions,
texture caching, and the CDROM file formats page for the TIM layout); psx-spx gives no rasterizer arithmetic, so where it is
silent `gpu_soft` copies the behaviour PCSX-Redux was measured to have (the R items below, marked **R4, R6, R9, R10, R14** in the code and the
choices), and where Redux contradicts psx-spx it keeps psx-spx. The GPU modelled is the late retail one (GP1(10h)
index 7 reads 2) with 1 MB VRAM.

**API** (`gpu_soft.h`): `gpu_soft_gp0(words, count)` decodes and executes the commands in a word stream (several per call;
returns the number executed); `gpu_soft_gp1(word)`; `gpu_soft_status()` (GPUSTAT), `gpu_soft_gpuread()`;
`gpu_soft_vram()` (`const u16 *`, row-major, bit 15 the mask bit), `gpu_soft_vram_hash()` (FNV-1a 32 over the 1 MiB as
little-endian bytes: the number to compare with another renderer), `gpu_soft_read_vram(x, y, w, h, out)` (the GP0(C0h)
read as a call); `gpu_soft_display()` (GP1 05h..08h/03h/04h/02h state, for a future presenter); `gpu_soft_stats()` /
`_stats_reset()`; `gpu_soft_reset()`; `gpu_soft_sink` (a `GpuPrimSink` feeding `gpu_soft_gp0`) and `gpu_soft_install()`
(`gpu_set_prim_sink(gpu_soft_sink, NULL)`: `DrawOTag` then renders). Nothing is presented yet.

**Decoder.** Every GP0 command has its psx-spx length (polygons by shading/quad/texture, lines and polylines, rectangles,
the three transfers, fill, E1h..E6h, the NOPs and the one-word unknowns). A polyline ends at a word with
`(w & F000F000h) == 50005000h`, looked for from the third vertex on (in a shaded one in place of the colour word). Textured
polygons and rectangles are decoded to their exact length and counted in `textured` as well as in `polygons`/`rects`. A command whose words run past the end of the call is counted in
`overrun` and the rest of the call is skipped: nothing is read past the buffer. The data phase of GP0(A0h) may continue in
later calls (and in a call that then goes on with commands); GP1(01h) cancels it. A GP0(C0h) read is delivered through
`gpu_soft_gpuread` (two pixels a word, low first) with GPUSTAT bit 27.

**Tracked GPUSTAT bits:** 0..10 (E1h), 11/12 (E6h), 13 (1 while interlace is off), 15, 16..22, 23 (GP1 08h/03h), 24 (the
GP0(1Fh) IRQ flag, GP1(02h) clears), 25 (DREQ from the DMA direction), 26 and 28 (always ready), 27 (read pending),
29..30 (direction). Not tracked: 14, 31. A fresh GP1(00h) reads 14802000h. GP1(10h) returns the v2 values (texture
window, draw area, offset, 2 for index 7, 0 for 8); a GPU-info read of anything else keeps the latch.

**Drawing.** Monochrome and Gouraud triangles/quads, lines/polylines, rectangles (variable, 1×1, 8×8, 16×16); vertices
are 11-bit signed plus the drawing offset (the sum of a polygon or line vertex wrapped to 11 bits, R14; a rectangle's is not); the draw area is inclusive; the primitive's size limit (an edge beyond 1023
horizontally or 511 vertically is not drawn, counted in `dropped_size`); semi-transparency (the four ABR modes on 5-bit
channels); the mask bit (set while drawing, check before writing, for the drawing commands and both copies); ordered
dithering with psx-spx's matrix (Gouraud polygons, modulated textured polygons and all lines; flat polygons, raw textured
polygons and every rectangle are not dithered); 24-bit
to 15-bit by `>> 3` after the dither. The fill ignores area, offset and mask (x rounded down to a multiple of 16, the
width up to one; width and height are masked first (`& 3FFh`, `& 1FFh`), so a width of 400h or 0 and a height of 200h or 0 draw nothing); the transfers wrap at the VRAM edges without carry.

**Choices where psx-spx is silent or ambiguous** (each is a `CHOICE` comment in `gpu_soft.c`; 2, 3, 7 and 11 were the round-1/2 choices
and are superseded by the measured rules R9, R6, R4 and R9, noted in each item):
1. Triangle sampling: a pixel at its integer position; drawn when inside or on a top or left edge, never on a bottom or
   right edge (so the two triangles of a quad cover the shared diagonal exactly once). Edge functions in 64 bits.
2. Interpolation (**superseded by R9**, task pcfid): was exact barycentric integers, round-half-up
   (`floor((2 * sum + area) / (2 * area))`). Now the 16.16 fixed-point stepping of R9 (gradient truncated towards zero, +0.5,
   from the first vertex); a flat colour is still exact. R10 adds the colour pairs of an undithered textured Gouraud polygon.
3. Lines (**superseded by R6**, task pcfid): was a DDA along the major axis with round-half-up minor coordinate and colours.
   Now R6's geometry (drawn from the left vertex, the x-major/y-major formulas) and Gouraud colours; both end pixels are still
   drawn (psx-spx), a line of two equal vertices is one pixel in the first colour, lines are still dithered (psx-spx; Redux does not, R7).
4. The draw area's right/bottom coordinates are inclusive.
5. A quad is the triangles 0,1,2 and 1,2,3, each size-checked on its own three edges, so an oversize triangle does not take
   the other with it (vertices 0 and 3 are never compared).
6. B/2+F/2 is `(B+F) >> 1` (one rounding), F/4 is `F >> 2`.
7. VRAM→VRAM copy (**superseded by R4**, task pcfid): was read-all-first, direction-independent. Now forward, row by row and pixel
   by pixel, reading the live VRAM, so an overlapping copy smears.
8. The size fields of the rectangles and copies are masked as psx-spx says (`& 3FFh`, `& 1FFh`), a masked 0 is the
   maximum for the copies and nothing for the rectangles. (Round 3a: Redux draws nothing for a 0 size; for a copy of width 1025 or height 513 it moves 1024 columns or 512 rows (R5).)
9. Interlace field bit 13 is not tracked with interlace on; GP1(09h) (VRAM size) is ignored (1 MB).
10. Draw to display area (GP0(E1h) bit 10, DFE) is stored and shown in GPUSTAT bit 10, but there is no display-area write
    protection: drawing inside the displayed region writes the same pixels with DFE clear or set. psx-spx's DFE definition
    describes a prohibition while its draw-to-display page questions the hardware behaviour; the round-3 comparison with
    PCSX-Redux decides (round 3a: `draw-to-display` matches, Redux has no protection either). Implementing a protection is not
   wanted. Pinned by `test_draw_to_display`.

**Textures (round 2).** Textured triangles and quads (flat-modulated, Gouraud-modulated, raw) and rectangles (variable,
1×1, 8×8, 16×16), from psx-spx's "Texture Bitmaps", "TPage Attribute", "Clut Attribute", "GP0(E1h)/(E2h)", "Render Polygon
Commands", "Render Rectangle Commands" and the modulation/semi-transparency notes of "GPU (MISC)":
* texels: 4-bit (four to a halfword, the first in the low nibble) and 8-bit (two, the first in the low byte) through a CLUT row
  (16 or 256 halfwords at the attribute's x * 16, y), 15-bit direct; texture page type 3 acts as 15-bit; coordinates are 8 bits
  and wrap; the texture window (E2h: `u' = (u & ~(mask * 8)) | ((offset & mask) * 8)`, per axis) is applied before the page;
  reads wrap at the VRAM edges;
* texel 0000h is not drawn; any other texel is drawn, its bit 15 selecting semi-transparency for a semi-transparent command
  (the page's ABR from E1h, for polygons the one their attribute just set) and becoming the pixel's bit 15 (E6h still applies:
  bit 0 forces it, bit 1 write-protects);
* modulation: `texel * colour / 80h` per channel, saturating; raw (command bit 0) ignores the colour; a flat polygon's colour
  is the first word's, a Gouraud one's is interpolated;
* the page: a polygon's second UV word is its tpage attribute: bits 0-8 and 11 replace those of E1h (GPUSTAT follows), bits
  9-10 (dither, draw-to-display) and 12-13 (the rectangle flips) are left alone; the first UV word's upper half is the CLUT.
  The attribute is taken also by a polygon too large to be drawn. A rectangle uses E1h's page and takes its CLUT from its UV
  word; E1h bits 12/13 flip it (this GPU is a v2: psx-spx says rectangle flip works on a late console, GP1(10h) 7 reads 2),
  counting `u` down / `v` down from the UV word's corner.

Further **choices** (each a `CHOICE` comment):
11. The texel coordinates of a pixel are interpolated like the colours, at the integer position (**superseded by R9**, task pcfid:
    they were barycentric round-half-up; now the 16.16 stepping), so a 1:1 mapping of an axis-aligned quad is exact and a 2:1
    minification samples `(d + 1) >> 1` where the ties fall that way (a binary-exact gradient).
12. A 5-bit texel channel `c` enters the modulation as `c << 3` (8-bit), the product is `>> 7` (floor), saturated at 255, then
    dithered (if it is) and shifted `>> 3`: a colour of 80h without dither returns `c` exactly.
13. Dithering: modulated polygons, flat or Gouraud, dither when E1h says so (kept as psx-spx says: Redux does not dither a flat
    one, R11); raw ones never (also with the Gouraud bit set, whose colours a raw texture ignores). Rectangles never dither.
14. E1h bit 11 (the 512-line page half) is ignored: the VRAM is 1 MB and GP1(09h) is not modelled.
15. A clipped rectangle keeps the texel coordinates of its own corner: pixel `(x, y)` reads `(U ± (x - x0), V ± (y - y0))` with
    x0, y0 the unclipped corner.
16. **Texture cache: not modelled.** psx-spx describes a 2 KB texture cache and a CLUT cache (flushed by GP0(01h) and by page
    changes); this renderer reads VRAM afresh for every pixel, so a texture or CLUT overwritten without a cache flush
    shows its new content at once where the hardware may still use stale entries. Round 3a: `tex-cache` matches Redux (which
    has no such cache either, so this says nothing about the hardware).

**Test** (`build/pc/pc_gpusoft`, `src/pc/gpusoft/gpusoft.c`; `tests/test_pc_gpusoft.py` builds and runs it, also under
ASan/UBSan): expected values worked out by hand from psx-spx, then compared pixel by pixel: GP1 and GPUSTAT, the length of
every command byte 00h..FFh (each with its exact words and a sentinel after it) and the class counters, polylines and their
terminator, the overrun paths, fill rounding and wrap, triangles (the top-left rule, all six vertex orders, a shared edge
covered once), quads, a Gouraud ramp with and without dither, the four semi-transparency modes, the mask bit, draw area,
offset and size limits, lines and polylines, every rectangle size, the three transfers (wrap, split data phase, overlap),
and one end-to-end scene: `ClearOTagR` + `addPrim` of hand-made packets (a `P_TAG` and raw words) drawn by `DrawOTag`
through the installed sink. It prints the scene's VRAM hash (`pc-gpusoft: scene VRAM hash 0x...`, `5f44497b`: unchanged by
round 2 and by task pcfid), the seed for round 3. Round 2 adds, in the same program: 4-bit/8-bit/15-bit texels with CLUT rows and the transparent
texel, bit-15 semi-transparency in all four modes, raw against modulated (saturation, 80h identity, black), the texture
window, every rectangle size, a clipped corner, the flip bits, textured triangles and quads (1:1 and minified), Gouraud
modulation, the dither matrix on modulated polygons, the per-polygon texpage state in GPUSTAT/E1h, the libgpu calls below
(packets word for word, `DRAWENV`/`DISPENV` end to end), and the **exit-test-1 scene**.

**The exit-test-1 scene** (`test_tim_scene`): a synthetic 4-bit TIM built in the test (psx-spx's layout: ID 10h, flags, a CLUT
block `{size, x, y, w, h, data}` and an image block the same way), uploaded with two `LoadImage` calls from the file's bytes, a
`POLY_FT4` made with `setPolyFT4`/`setXY4`/`setUV4`/`getTPage`/`getClut`, a `TILE` and a `DR_MODE` linked with `addPrim` into a
`ClearOTagR` table, `PutDrawEnv` with a background fill first, `DrawOTag`; every pixel of the 80 × 64 area is checked
against hand-derived expectations and the scene is run twice, with the table and primitives in `ps1ram` (and the TIM in
`ps1ram`) and in `PRIM_BUF` buffers (and the TIM on the stack): the VRAM hashes must be equal. It prints
`pc-gpusoft: exit-test-1 scene VRAM hash 0x4dd49c95` (also unchanged by task pcfid), the second seed for round 3.
The checks of task pcfid (`test_measured_rules`) are worked out by hand from the R rules and say which R item each pins.

## Comparing with PCSX-Redux

`make pc-vram` (`tools/pc/redux_vram.py`; needs `make redux` and `make pc`'s exporter, **not** part of `make`, `make check`,
`make pc-test` or `tools/ci_local.sh`) plays 98 synthetic scenes through `gpu_soft` and through PCSX-Redux and compares the
two 1024×512 VRAMs. Nothing game-derived is involved: the scenes are generated by `src/pc/gpusoft/sweeps.c` and `scenes.c`
(the part-1 OT scene and the TIM scene, whose words are what the OT walker delivers to the sink, plus sweeps of every
CHOICE above and two probes added by task pcfid), the player is our own MIPS assembly file, the disc is not used. About 70 s. Since task
pcfid the run **judges** each difference against `config/pc_vram_acknowledged.yaml` (step 4 below).

**How it runs.**
1. `pc_gpusoft --export-scenes DIR` writes `DIR/scenes.bin` (per scene: name, cell size, the exact GP0/GP1 word stream; `gpu_soft`
   has a tap, `gpu_soft_set_tap`, that records what it was given) and `DIR/ours/NNNN.vram` (its VRAM, 1 MiB, little-endian
   halfwords). A scene is a list of **chunks**, one per tap
   event: kind 0 a GP0 command word with its parameter words, 1 GP1 words, 2 the image words of the GP0(A0h) just sent, 3 the
   GPUREAD words of a GP0(C0h) (payload = what gpu_soft returned, the reference; not input: gpu_soft's GPUREAD words are these
   chunks of `scenes.bin`, read back by `Scene.reads()`, there is no separate file for them). Every scene starts with GP1(00h)
   and four GP0(02h) fills of 512×256 pixels in colour 0, which tile the whole VRAM: both sides start from the same state.
   (A single 400h×200h fill would not do: psx-spx masks it to an empty fill, and GP1(00h) does not touch VRAM. The recorded
   reset is also run on dirty VRAM in `pc-gpusoft` and by `tests/test_pc_gpusoft.py`: it must give the same VRAM as
   `gpu_soft_reset()`.)
   The exporter refuses a scene that cannot measure what it claims (exit 1 with a `scenes:` line): `scenes.c` records every
   drawing-area command (E3h/E4h) and fails a scene whose first primitive (command byte 20h..7Fh) comes before both were sent
   (the reset's area is (0,0)-(0,0), which clips every primitive: this is how `semi-poly` and `semi-rect-line` drew nothing in
   r2), and, after saving a scene's VRAM, replays its words on gpu_soft **without the primitives and without the reads** and
   fails the scene when the VRAM comes out the same (its drawing changed nothing). The first test is a stream property
   (sound for the omission it names, checked again in Python by `tests/test_redux_vram.py` over the exported scenes, with a
   negative control); the second one is per scene, so it cannot see a scene in which only part of the drawing is invisible:
   for that, r3 counted per primitive (a throw-away audit, not kept) how many primitives of each scene change nothing:
   `tri-tiny` 2527 of 7680 and `tri-degenerate` 5 of 12 (zero-area triangles by design), `tri-flat-random`/`gouraud-tri*`
   about 2 %, `line-edges` 3 of 20, `rect-clip`/`area-clip`/`tex-rect-clip`/`tex-rect-4` the clipped cases by design, one
   primitive each in `semi-poly`/`semi-rect-line` (a dark colour in a subtract or quarter mode over the black stripe, so
   nothing to change), and in `fill-state` its first rectangle, which the old draw area clipped (it now sets the mask bit its
   next steps assume). `tri-offset-overflow` was the one scene that drew nothing at all on our side (all its triangles
   outside the area before the offset wrap) and is redesigned: see R14.
2. `tools/pc/redux/gpu_player.S` (assembled and linked with `mipsel-linux-gnu-as`/`ld`, wrapped in a PS-X EXE by `tools/psxexe.py`)
   is the guest. It sits at 0x80010000 with a 0x40-byte mailbox; the Lua driver `redux/gpu_vram.lua` copies a scene into
   `IN_BUF` (0x80020000) and the guest writes its words to the ports (GP0 at 0x1F801810, GP1 at 0x1F801814); no DMA. **Port
   protocol** (psx-spx, "GPU Status Register", ready bits: bit 26 "gets set when the GPU wants to receive a command. If the
   bit is cleared, then the GPU wants to either receive additional parameters/data or it is busy with command execution";
   bit 27 "gets set after sending GP0(C0h) and its parameters, and stays set until all data words are received"): per chunk,
   kind 0 waits for bit 26 = 1 before the command word only, its parameter words follow with no wait (bit 26 reads 0 exactly
   then); kind 1 (GP1, the control port, tied to no ready bit) and kind 2 (the image data of an A0h) are written at once; kind 3
   waits for bit 27 = 1 before each GPUREAD word, appends it to a log (written as `redux/NNNN.reads` for a differing scene) and, after the last expected word, checks that
   bit 27 has dropped. Every wait is bounded, so a renderer that disagrees on a transfer's length is reported (mailbox error
   bits: 1 bit 26 never came before a scene's command, 2 bit 27 never came, 4 bit 27 still set after the last expected read
   word, 8 the final VRAM image is partial or missing, 16 the final readback command was sent but no read data came, 32 bit 26
   never came before the final readback command, 64 the same after the recovery below), never a hang. The scene
   ends with GP1(01h) (reset the command buffer) and the guest reads all of VRAM back with GP0(C0h) at (0,0) 1024×512
   into `VRAM_BUF` (0x800C0000), and sets the marker `0x600DF00D` in the mailbox. The readback keeps the protocol: its command
   word is written only after bit 26 reads 1; when bit 26 never comes (bit 32), no word of the readback is written at all,
   and when the command was sent but no data came (bit 16) the cause is not guessed (a pending upload would show as bit 26
   low, which is bit 32). Either way the guest resets with GP1(00h) (VRAM stays), waits for bit 26 again and sends the
   readback once more; if that fails too the scene has no image (bits 64 and 8, VRAM_BUF is then the previous scene's and the
   scene is reported as differing). (`tests/test_redux_vram.py` runs the
   player on a small R3000 interpreter against a strict GPU model that follows exactly the quoted rules and rejects a
   command word sent while bit 26 is clear; the earlier "wait before every word" protocol fails that test; every run
   through that model asserts no violation, that no readback word became image data, and, for a GPU whose upload never
   ends or that never wants a command, that the recovery writes nothing before it.) Lua has no VRAM accessor, so the readback through the GPU's own C0h path is the extraction
   (it is also what a real console would do); a Lua `Exec` breakpoint on the guest's `sync_point` dumps `VRAM_BUF` when the
   marker is set and loads the next scene, one on `finished_spin` ends the run (`PCSX.quit`). One Redux process for all scenes.
3. The driver compares each pair: `MATCH`, or `N px differ`, the bounding box, the maximum per-channel difference (5-bit),
   the number of mask-bit (bit 15) differences and, for scenes laid out in cells, how many cells differ. Differing scenes get
   `ours`/`redux`/`diff` PNGs under `build/pc/vram/diff/` (and `redux/NNNN.vram`); nothing leaves `build/`. The last line is
   `pc-vram: N scenes, M match, K acknowledged, U unexpected (Redux <git short> -interpreter -softgpu)`; exit 0 every difference
   acknowledged, 1 an unacknowledged difference or a Redux failure, 2 setup error (step 4). A scene also differs when its GPUREAD words differ or Redux delivered another number of
   them (reported with the first differing word, and with the guest's error bits), even when the VRAMs are equal. Everything
   the runner writes (output directory, scratch) must resolve under this repository's `build/`: `--out` or `--log` outside
   it is exit 2 before anything runs (`tests/test_redux_vram.py`); the scratch is `build/pc/vram-work`.

4. **The acknowledged list** (`config/pc_vram_acknowledged.yaml`, `--acknowledged FILE`; versioned, scene names and counts only): per scene
   its R item(s), a one-line reason and optionally the number of differing VRAM pixels. A differing scene that is listed prints as
   `ACK    <name>: ... [R1: reason]`; one that is not listed prints `DIFF   <name>: ...` and fails; a listed one whose pixel count is not the
   recorded one prints `DIFF` with `[acknowledged, but the count changed: listed N, now M]` and fails (so a change is looked at, not
   absorbed: update the list and say why); a listed scene that now matches prints `MATCH` and a `note:` line (remove the entry). A GPUREAD-only
   difference is judged the same way with `px: 0`. A malformed list (not a mapping, a repeated key at any level, a merge key `<<`, an anchor or alias, an unknown key, an empty `items`, a name
   that is not an `R<n>`, an empty or multi-line note, a bad `px`) or an entry for a scene that does not exist is exit 2 before Redux
   starts (`tests/test_redux_vram.py`, which also checks that the shipped list names real scenes and that every R item it cites is a
   bullet of the record below).

**Which renderer runs.** The software one: the command line passes `-softgpu` explicitly (`-no-ui -lua_stdout -interpreter
-softgpu -debugger`), the OpenGL renderer needs a window (`-no-ui -openglgpu` core-dumps at start-up here), and the run
with no renderer flag produced byte-identical VRAMs for all 77 scenes of round r1. The line above repeats the flags and the Redux commit
(`git rev-parse` in `bin/pcsx-redux`). The CPU is the interpreter (as `tools/smoke.py`), `nice -n 10`, its own process group,
a scratch directory, the wall-clock timeout; Redux is never `pkill`ed.

### Results after the ruling (task pcfid r1)

`pc-vram: 98 scenes, 44 match, 54 acknowledged, 0 unexpected` (r3: 96 scenes, 33 match, 63 differ; the two new scenes are the probes
`rect-offset-overflow` and `tex-gouraud-clip`, both match). Every one of the 54 is acknowledged in `config/pc_vram_acknowledged.yaml`:

| R item | scenes (VRAM pixels differing before → now) |
|---|---|
| R1 fill | fill-wrap (58880 → 58880; also R2), fill-height-edge (16400), fill-x-unaligned (280), fill-width-edge (6112): psx-spx kept |
| R2 VRAM edge | xfer-cpu-wrap (1280), xfer-vram-wrap (5200), read-right, read-bottom, read-both, read-odd-wrap (GPUREAD words only); with R5 also xfer-vram-size-w1025 (2048), -h512 and -h513 (204800 each); with R13 tex-vram-wrap (16512): psx-spx kept |
| R3 mask | mask-xfer (1789): psx-spx kept |
| R5 sizes | xfer-vram-size-w0 (320), -h0 (512), xfer-cpu-size-w1025 (1), -h513 (3), -w0 (1024), -h0 (1024), read-size-w0, -h0, -w1025, -h513 (GPUREAD words): psx-spx kept |
| R7 lines dithered | flat-line-dither (123 → 116), line-flat-dither (5147 → 3806), line-gouraud-dither (6833 → 3980): psx-spx kept; what is left of the line scenes after R6 is the dither only |
| R8 line at the area's right/bottom | polyline (9434 → 1), line-edges (239 → 7): psx-spx kept |
| R11 flat-modulated texture dither | tex-quad-8-flat-dither (37534 → 37416), tex-modulate-dither (57289): psx-spx kept |
| R12 rectangle flips | tex-rect-15-flip (10299), tex-rect-4-flip (8989), tex-rect-clip (12770): psx-spx kept |
| R9 (and R10) residual | gouraud-tri (27 → 49), -dither (47 → 55), gouraud-quad (74 → 89), -dither (88 → 99), gouraud-ramps (78 → 71), -dither (39 → 41), semi-poly (44 → 206), mask-draw (5 → 8), tex-quad-15-raw (387 → 15), -8-raw (233 → 20), -4-raw (426 → 274), -15-mod80 (1293 → 796), -4-mod80 (428 → 88), tex-quad-15-gouraud (22176 → 321), -gouraud-dither (599 → 312), tex-quad-4-gouraud-dither (394 → 48), tex-tri-15-gouraud (11366 → 18), -gouraud-dither (221 → 24), tex-quad-15-flat (346 → 9): the rule is copied, the fit is not exact |
| now matching | tri-offset-overflow (R14, was 2460), xfer-vram (R4, was 4480), line-flat, line-gouraud, line-axes (R6), semi-rect-line (R6), tex-tri-15-raw, -8-raw, -4-raw (R9; were 217, 222, 237) |

Where a count is the same before and after the scene was not touched by the applied rules. The R9 rows are the honest cost of copying a
rule that is a fit: the colour and texel stepping of the 16.16 rule is exact for most pixels (`tex-quad-15-gouraud` 22176 → 321, `tex-tri-15-gouraud`
11366 → 18) but the structured scenes live at ties, and Redux's own rule is not known to the last step (see "Uncertain" below);
the Gouraud scenes got worse (27 → 49 px for `gouraud-tri`) because the exact round-half-up of CHOICE 2 happened to agree with Redux at the ties of those
particular scenes while the fit does not (every difference is one 5-bit step, in either direction: e.g. 27 channels where Redux is higher and
22 where it is lower in `gouraud-tri`; `semi-poly` 170 and 44). Variants of the fit were tried on these scenes and the specified rule won (below).

### Results before the ruling (task pcredux r3, gpu_soft unchanged)

`pc-vram: 96 scenes, 33 match, 63 differ` (r2: 95 scenes, 36 match, 59 differ; r1: 77 scenes, 32 match, 45 differ; stable over
two runs, the report lines identical). What changed against r2: `semi-poly`, `semi-rect-line` and `tri-offset-overflow` went from MATCH to
DIFF (r2's matches were vacuous: the first two drew nothing, the third drew nothing on our side; now they draw, and the
differences are R9, R6/R7 and R14 below), `xfer-vram-size-wh` is replaced by `xfer-vram-size-h512` and `-h513`, `-w1025` is
redesigned (2048 px now, was 126) and the two `xfer-cpu-size` scenes with a guest error now say "no read data came" (bit 16)
instead of the unproven "a transfer was still waiting for data"; every other scene has the same line as in r2. Matching:
ot-scene, tim-scene, fill-basic, fill-state, tri-orders, tri-flat-random, tri-tiny, tri-degenerate, quad-shared-diagonal-semi,
quad-concave-semi, tri-offset, tri-oversize, flat-dither, mask-line, rect-var, rect-fixed, rect-clip, xfer-cpu, area-clip,
area-clip-line, draw-to-display, tex-modulate, tex-semi, tex-window, tex-rect-15/8/4, tex-page-state, tex-cache, and the
GPUREAD scenes read-inside, read-odd (an odd pixel count: the padding halfword too), read-row and read-1x1. So the top-left rule and the
shared diagonal (CHOICE 1, 5), flat dithering rules, offsets within the 11-bit range, size limits, the texture window, the
texel-bit-15 semi-transparency, the texture-page state, the missing texture cache
(CHOICE 16: `tex-cache` matches) and the missing draw-to-display protection (CHOICE 10: `draw-to-display` matches) agree with
Redux to the pixel; so do the semi-transparency modes for flat polygons and rectangles (`semi-poly` and `semi-rect-line` differ
only in Gouraud-shaded polygons and in lines, below). Differing scenes (pixel counts; max = largest per-channel difference in 5-bit units):

| scene | px | what differs | reading |
|---|---|---|---|
| fill-wrap, fill-height-edge, fill-x-unaligned, fill-width-edge | 58880, 16400, 280, 6112 | fill geometry | Redux deviates from psx-spx (R1) |
| xfer-cpu-wrap, xfer-vram-wrap | 1280, 5200 | transfer crossing the VRAM edge | Redux deviates (R2) |
| mask-xfer | 1789 (1739 mask bits) | transfers and the mask settings | Redux deviates (R3) |
| xfer-vram | 4480 | overlapping VRAM→VRAM copy | CHOICE 7, Redux copies forward and live (R4) |
| xfer-vram-size-w0, -h0 | 320, 512 | VRAM→VRAM copy with width 0, height 0, one scene each (a 64×64 image at (0,0), destination (500,400) and (500,420)) | Redux copies nothing, gpu_soft the maximum (R5) |
| xfer-vram-size-w1025 | 2048 | copy of 1025×2 from (0,0) (a distinct value in each of the 1024 columns) to (100,200) | gpu_soft: 1 column (masked width 1); Redux: all 1024 columns, column x at x (R5, R2) |
| xfer-vram-size-h512, -h513 | 204800, 204800 | copy of 400×512 and 400×513 from a band of 512 distinct row codes at (0,0) to (500,300) | both: Redux puts source row s on destination row s (the rectangle restarts at 0, R2); gpu_soft (512 rows) puts source row s on destination row (s+300) mod 512, i.e. destination row d holds source row (d-300) mod 512, and for 513 rows it copies one row (R5) |
| xfer-cpu-size-w1025, -h513, -w0, -h0 | 1, 3, 1024, 1024 | CPU→VRAM upload, the same fields; each scene ends with a recorded GP1(01h) | Redux deviates (R5; the first two also stay waiting for data, guest error bit 16) |
| read-right, read-bottom, read-both, read-odd-wrap | 16, 32, 32, 5 of 16, 32, 32, 5 GPUREAD words differ (VRAM equal) | GP0(C0h) rectangles crossing the right edge, the bottom edge, both, and 3×3 pixels from (1022,509) (odd count, ends exactly at the bottom) | Redux restarts the axis at 0 where gpu_soft wraps (R2 for reads) |
| read-size-w0, -h0, -w1025, -h513 | 0 of 512 words delivered, 0 of 512, 1 of 1, 2 of 2 differ (VRAM equal) | GPUREAD with a size of 0 / beyond the maximum | Redux offers no data for 0 (guest error bit 2) and more than gpu_soft for the larger sizes (R5, error bit 4) |
| line-flat, line-flat-dither, line-gouraud, line-gouraud-dither, line-axes, polyline, line-edges | 1780, 5147, 5465, 6833, 930, 9434, 239 | line pixels, colours | CHOICE 3, psx-spx silent; Redux's rule is exact (R6), plus lines not dithered (R7) and the VRAM edge (R8) |
| semi-rect-line | 370 | only semi-transparent lines and the polyline (y 103..190; the rectangles agree) | R6, R7 |
| semi-poly | 44 (max 1) | one column (x 692) of a semi-transparent Gouraud triangle and quad | R9 (ties) |
| tri-offset-overflow | 2460 | three triangles whose vertex + drawing offset is beyond ±1024 | Redux wraps the sum to 11 bits (R14) |
| flat-line-dither | 123 (max 1) | dither on a flat line | Redux does not dither lines (R7) |
| gouraud-tri, -dither, gouraud-quad, -dither, gouraud-ramps, -dither, mask-draw | 27, 47, 74, 88, 78, 39, 5 (max 1) | a colour one 5-bit step off at ties | CHOICE 2: the hardware's fixed-point stepping (R9) |
| tex-quad-15/8/4-raw, tex-tri-15/8/4-raw, tex-quad-15/4-mod80 | 387, 233, 426, 217, 222, 237, 1293, 428 | the sampled texel of a pixel | CHOICE 11, UV interpolation (R9) |
| tex-quad-15-gouraud, tex-tri-15-gouraud | 22176, 11366 | modulation colour | undithered textured Gouraud steps its colour per pixel pair (R10) |
| tex-quad-15-gouraud-dither, tex-quad-4-gouraud-dither, tex-tri-15-gouraud-dither, tex-quad-15-flat | 599, 394, 221, 346 | UV at ties (as above) | R9 |
| tex-quad-8-flat-dither, tex-modulate-dither | 37534, 57289 (max 1 for the latter) | dither of a flat-modulated texture | Redux does not dither it (R11) |
| tex-rect-15-flip, tex-rect-4-flip, tex-rect-clip | 10299, 8989, 12770 | flipped rectangles | Redux ignores E1h bits 12/13 (R12) |
| tex-vram-wrap | 16512 | texture beside the VRAM edge | its upload crosses the edge (R2); Redux also reads texels linearly (R13) |

**What Redux does** (all measured as a black box, never from its source; the formulas were fitted on probe scenes and checked
against hundreds of random ones; the measured record, kept as it was). Where psx-spx is explicit, `gpu_soft` follows psx-spx and the
line says so; since task pcfid each item ends with **Applied** (copied into `gpu_soft`: R4, R6, R9, R10, R14) or **Kept** (psx-spx
kept, the scenes acknowledged; R1, R2, R3, R5, R7, R8, R11, R12, R13).
* **R1 Fill** (psx-spx, "Masking and rounding for FILL command parameters": `x & 3F0h`, `y & 1FFh`, width `((w & 3FFh) + 0Fh) & ~0Fh`, height `h & 1FFh`; a zero width or height draws nothing, unlike the copies' 0 → maximum; `gpu_soft` follows this): Redux keeps x exact, rounds the width up
  to a multiple of 16 (0 and 400h are 1024), does not mask the height (200h is 512 rows, more is clamped to 512, 0 draws nothing). **Kept.**
* **R2 Crossing the VRAM edge** (psx-spx: the transfers wrap): in a fill, a CPU→VRAM upload and a VRAM→VRAM copy whose rectangle
  would cross x = 1024 or y = 512, Redux restarts that axis at 0 (a 256-wide upload at x = 960 lands at x = 0..255). The same for a
  GP0(C0h) read (r2, `read-right/-bottom/-both/-odd-wrap`): reading 8×4 from (1020,10) delivers the pixels of x = 0..7, a read of
  8×8 from (10,508) those of y = 0..7, both together those from (0,0); where gpu_soft wraps (x = 1020..1023, 0..3). **Kept.**
* **R3 Mask** (psx-spx: E6h applies to the copies): Redux's CPU→VRAM and VRAM→VRAM transfers ignore the set/check mask bits. **Kept.**
* **R4 Overlapping copy**: forward, row by row, pixel by pixel, reading the live VRAM (so the overlap smears); `gpu_soft` read
  the whole source first (CHOICE 7). **Applied** (psx-spx is silent): `xfer-vram` matches.
* **R5 Sizes** (psx-spx: `((n-1) & 3FFh)+1` and `((n-1) & 1FFh)+1`, 0 → max). Measured per case, each in its own scene, so one
  case cannot consume another's words (r1's two combined scenes did: Redux took the following commands as image data). The
  copy scenes are built so that an unchanged destination means nothing was copied, and what did arrive says how much and from
  where, whatever clamp, mask, wrap or restart is applied at the edge: the destination starts as 0 and is disjoint from the
  source, the source holds nonzero values that differ per row (`-h512`/`-h513`: 512 row codes) or per column (`-w1025`: 1024
  column values). (r2's `-wh` scene put source (0,0) and destination (0,300) on rows that coincide after the height-513 edge
  adjustment, so its "nothing changed" proved nothing, and its reading "a height beyond 512 is ignored" was wrong.)
  * VRAM→VRAM copy: width 0 and height 0 copy nothing (320 and 512 pixels differ from gpu_soft's maximum, exactly the image's
    pixels in those rectangles; psx-spx: the maximum). Width 1025 delivers both rows with a different value in each of the
    1024 columns, the value of column x at column x (not shifted by the destination x of 100: the R2 restart), so at least
    1024 columns were copied; the measurement cannot tell 1024 from 1025 (a 1025th column would repeat column 0 onto column 0);
    gpu_soft copies 1 column. Height 513 (and the control 512, which gpu_soft also copies in full) delivers 512 distinct
    rows, row y of the destination band holding source row y (again R2: the destination y of 300 plus 512 rows crosses the
    edge and the rectangle restarts at 0; gpu_soft wraps: row (y-300) mod 512); the extra 513th row, if copied, would put source
    row 512 = row 0 on the first destination row, the same value, so 512 and 513 rows are not told apart. gpu_soft copies one row
    for 513 (masked height 1). So the copy is neither ignored nor masked at height 513.
  * CPU→VRAM upload: width 0 and height 0 draw nothing, and the case is cleanly finished; for width 1025 and height 513 Redux
    draws nothing and no read data followed the guest's final readback command (error bit 16): the upload was left waiting for
    data after the words gpu_soft's masked size needs (1 word and 2 words), so it expects more (its clamped length is not
    measured: that needs a raw framing of the data phase). GP1(01h) alone does not end that state; GP1(00h) did (VRAM kept) and
    the second readback worked. The guest's readback command was sent after bit 26 read 1, so Redux does not clear bit 26
    while an upload waits for data (as psx-spx says it does): the player cannot tell from bit 26 alone, and takes no stand on
    where the three readback words went (the likeliest: into the upload as image data, which GP1(00h) discarded; not
    measured). Partial uploads are never visible in its VRAM.
  * GPUREAD (C0h): width or height 0 offers no data at all (psx-spx: 0 → max, 1024×512 words); width 1025 and height 513 offer
    more data than gpu_soft's masked size (bit 27 still set after its last word) and other words (the clamped rectangle).
    These four scenes' images hold zero outside the four 64×64 corners, so they say how many words arrive, not which pixels
    beyond the corners.
  The old reading "a larger value is clamped" holds for the copy's width and for the read's sizes only in the sense above;
  `xfer-cpu-size`'s r1 count of 3069 mixed these cases up and is replaced by the separate counts. **Kept** (R5 as a whole). The upload scenes
  (`xfer-cpu-size-*`, the destination starts as 0 and the pattern words are nonzero) have no such blind spot: a pixel arrived
  or it did not; the two with guest error bit 16 show 1 and 3 pixels of gpu_soft and nothing of Redux.
* **R6 Lines**: always drawn from the left vertex (smaller x, then smaller y), with n = max(|dx|, |dy|), da the minor delta.
  x-major: pixel j at `x = sx + j`, `y = sy ± floor((da*(2j+1) + n - 1) / (2n))`; y-major: `y = sy ± j`, `x = sx ± floor((2*da*j + n - 1) / (2n))`.
  A Gouraud line has its first colour at that left end (Redux does not swap the colours with the endpoints); per channel
  `floor((a*n + (b-a)*i) / n)` on 8 bits, then `>> 3`. 441 probe lines (|d| ≤ 10) and 60 random long lines: zero differences
  apart from R8. **Applied** (psx-spx gives no algorithm): `line-flat`, `line-gouraud`, `line-axes`, `semi-rect-line` match; what is left
  of the line scenes is R7 (dither) and R8.
* **R7 Line dither** (psx-spx: lines are dithered): Redux does not dither lines, flat or Gouraud. **Kept** (psx-spx): `flat-line-dither`,
  `line-flat-dither`, `line-gouraud-dither` stay acknowledged.
* **R8** A slanted line does not draw its pixels at x = draw-area right or y = draw-area bottom (the vertical/horizontal ones do).
  **Kept**: psx-spx includes the lower-right endpoint and clips only what lies outside the area, which Redux contradicts (`polyline`, `line-edges`).
* **R11 Flat-modulated textures** (psx-spx: every modulated texture polygon is dithered; this was the second half of the original R7
  bullet, renumbered so that each item has a number of its own): Redux does not dither a flat (non-Gouraud) textured polygon; a Gouraud one is
  dithered with psx-spx's matrix, exactly as `gpu_soft`. **Kept** (CHOICE 13): `tex-quad-8-flat-dither`, `tex-modulate-dither`.
* **R9 Interpolation**: u, v and colours are linear in screen space with a 16.16 gradient truncated towards zero and an initial
  +0.5, from the polygon's first vertex (of the area-sorted order): `value = (v0·65536 + 32768 + dx·(x - x0) + dy·(y - y0)) >> 16`,
  `dx = trunc((Δ·65536) / area)`. On 176,778 u/v samples of random textured triangles it misses 118–190, whatever base vertex and
  rounding of the gradient is taken, and the exact round-half-up of CHOICE 2/11 misses 141: the two differ only at ties, which
  structured scenes (slopes like (w-1)/w, 1/2, 2/3 on even sizes) hit all the time (this is where the scene gaps come from).
  **Applied** (psx-spx is silent), for u, v and the colours alike, from the first vertex of the triangle as given (a clockwise one swaps its
  second and third, the first stays; a quad's second triangle starts at its vertex 1): the tex-tri-*-raw scenes match and the others fall to
  tens of pixels, but the residual stays (the Gouraud and texel scenes under "R9 residual" above) and nothing derives the rule.
* **R10 Textured Gouraud, dither off**: the colour is evaluated once per pair of pixels counted from the span's first pixel
  (`x_colour = x_left + ((x - x_left) & ~1)`); 28 mismatches in 266,000 channel samples with R9's colour. With dither on, per pixel.
  **Applied.** The span clipped by the draw area (task pcfid, probe scene `tex-gouraud-clip`: a textured Gouraud quad whose left edge is cut by
  the area 0, 1, 2 and 3 pixels in): Redux counts the pairs from the **first pixel inside the draw area**, not from the unclipped
  span's first pixel (that reading differs from Redux in 1203 pixels of the scene; the applied one matches). `gpu_soft` does the same
  (the rasterizer only visits pixels inside the clip box).
* **R12 Rectangle flips**: E1h bits 12 and 13 do nothing (also with GP1(09h) = 1); u and v always count up. **Kept** (psx-spx: rectangle flip works
  on a late console): `tex-rect-15-flip`, `tex-rect-4-flip`, `tex-rect-clip`.
* **R13 Texture addressing**: texels (and CLUT entries) are read at the linear VRAM index `y*1024 + x`, so a page beside the right edge
  reads on into the next row where `gpu_soft` wraps within the row. (Not separated from R2 in `tex-vram-wrap`.) **Kept.**
* **R14 Drawing-offset overflow** (`tri-offset-overflow`; psx-spx gives the offset 11 signed bits and says nothing about a sum beyond
  them, gpu_soft adds in 32 bits so a vertex beyond the 1024×512 area is simply clipped): Redux wraps vertex + offset to signed 11
  bits. Triangles at x = -1100 (the sum of -1000 and an offset of -100) and x = -2000 and a triangle at y = -2000 are
  drawn at x = 948..987, x = 48..87 and y = 48..87 (820 pixels each: a 40×40 triangle; the in-range control, a 60×40 one placed by the offset without any overflow,
  agrees on both sides), and x = 2000..2020 (wrapped: -48..-28) draws nothing. Each case is placed so that a wrapping renderer draws inside the
  area and a non-wrapping one draws nothing; r2's version of the scene was entirely outside the area on both readings
  (a vacuous match). **Applied** (psx-spx gives the offset 11 signed bits and says nothing about the sum, so it is silent): the sum of a polygon
  or line vertex wraps to signed 11 bits, **after** the size check, which reads the arriving (unoffset) vertices because the wrap changes edge
  lengths (task pcfid r2; each quad triangle is still judged alone). A rectangle's position + offset is **not** wrapped: the probe `rect-offset-overflow` (task pcfid: the
  same five cases with rectangles) matches Redux with no wrap on our side, so Redux does not wrap it either.
* **Polyline terminator**: Redux also tests the command word of a shaded polyline against `(w & F000F000h) == 50005000h` and stops
  there; the sweeps avoid such a colour (psx-spx looks from the third vertex on). Not a rendering rule: `gpu_soft` follows psx-spx.

### What was applied (task pcfid r1; formerly "Proposals")

User ruling of 2026-10-02 ("hybrid"): `gpu_soft` follows psx-spx; where psx-spx is silent it copies Redux's measured behaviour; where Redux
contradicts psx-spx it keeps psx-spx and the scene is an acknowledged, explained deviation (`config/pc_vram_acknowledged.yaml`, step 4 above).
The round-r1 scratch measurements (cumulative variants of `gpu_soft.c`, scenes still differing out of 77; the patch lives untracked in
`build/pc/vram-proposal-scratch.patch`, reading only, the applied code was written fresh) are kept as the reason the items were worth taking:

| step | differ (of the 77 r1 scenes) |
|---|---|
| r1 gpu_soft | 45 |
| + R6 line geometry and Gouraud-line colours | 42 |
| + R7 no dither on lines | 39 |
| + R4 forward live copy | 38 |
| + R12 ignore the rectangle flips | 35 |
| + R7 no dither on flat-modulated textures | 34 |
| + R9 fixed-point stepping (texel gradient truncated, +0.5) | 31 |
| + R10 colour pairs of an undithered textured Gouraud polygon | 31 (tex-quad-15-gouraud 22176 → 321 px, tex-tri-15-gouraud 11366 → 18) |
| + R13 linear texture addressing | 31 |

| item | psx-spx | decision | in `gpu_soft.c` |
|---|---|---|---|
| R4 forward live copy | silent | **applied** | `exec_vram_copy` reads the live VRAM pixel by pixel |
| R6 line geometry, Gouraud-line colours | no algorithm | **applied** | `raster_line` |
| R9 16.16 stepping of u, v, colours | no algorithm | **applied** | `raster_tri` (gradient per attribute, truncated; +0.5; first vertex) |
| R10 colour pairs, undithered textured Gouraud | silent | **applied** | `raster_tri` (`pairs`; span counted from the first pixel inside the draw area, probe `tex-gouraud-clip`) |
| R14 vertex + offset wrap to 11 bits | silent about the sum | **applied** (polygon and line vertices; not rectangles, probe `rect-offset-overflow`) | `add_offset`, `sext11` |
| R1, R2, R3, R5 | explicit | kept psx-spx | acknowledged scenes |
| R7 line dither, R11 flat-modulated dither | explicit (lines and every modulated texture are dithered) | kept psx-spx | acknowledged scenes |
| R8 | explicit (the lower-right end pixel is drawn, only pixels outside the area are clipped) | kept psx-spx | `polyline`, `line-edges` |
| R12 flips, R13 linear texture addressing | explicit | kept psx-spx | acknowledged scenes |

The hand-derived tests of `pc_gpusoft` that changed (the offset test now uses an offset of 500, the reverse shaded line, the overlapping
copy) were re-derived by hand from the rules, each commented with its R item, and `test_measured_rules` adds checks per item (R6: x-major,
upward, y-major, reversed, vertical Gouraud lines; R9: grey triangles rising and falling with a gradient of 10922/65536 and a raw-texture u
gradient; R10: pairs, the clipped span, dither on; R14: a triangle whose vertex plus offset overflows and is drawn where the wrap puts it, the
positive overflow, a line, and the rectangle that is not wrapped). The seed hashes `0x5f44497b` and `0x4dd49c95` are **unchanged**: neither
scene (OT scene, TIM `POLY_FT4` scene) exercises an overlapping copy, a line, an offset overflow or a Gouraud/texel gradient with a
non-integer step.

**Uncertain.** The 16.16 stepping and the pair rule are fits, not derivations; the base vertex and the rounding at exact ties are
unresolved details. Variants of the gradient rule were replayed over the same 23 existing scenes (the Gouraud and textured scenes of
the table above, without the R11 flat-dither scene) against their saved Redux dumps. Differing pixels:

| Variant | same 23 scenes | six Gouraud scenes only |
|---|---:|---:|
| specified: truncation toward zero, first vertex | 2543 | 404 |
| ceiling gradient | 6552 | 436 |
| floor gradient | 3086 | 532 |
| rounded gradient | 4205 | 499 |
| topmost base vertex | 2553 | 414 |
| leftmost base vertex | 3789 | 342 |

None of the alternatives is a better fit over the whole population (the leftmost vertex wins only on the six Gouraud scenes and loses
by 1246 pixels over the 23); the specified rule was kept as ruled, with its residual acknowledged, and this does not establish an
exact Redux interpolation rule. The residual of one 5-bit step stays, in either direction, and is acknowledged under R9/R10. The y-major slanted Gouraud line colour
orientation was probed only as far as "first colour at the left end". The clipped-span rule of R10 comes from one probe scene
(`tex-gouraud-clip`, four clip depths).

## libgpu HLE

`src/pc/psyq/libgpu.c` implements, natively, the libgpu calls the game's C makes (and `StoreImage`, `MoveImage`,
`ClearImage`, `AddPrim`, cheap); the primitive types and `set*`/`get*` macros are in `include/psyq/libgpu.h` for both
platforms (sizes `STATIC_ASSERT`ed: `POLY_*`, `LINE_*`, `SPRT*`, `TILE*`, `DR_MODE/AREA/OFFSET/TWIN/MOVE/ENV`, `RECT`,
`DRAWENV` 92, `DISPENV` 20). Model: every call acts at once on the software GPU's GP0/GP1 ports, so a call has taken effect
when it returns and there is no pending state: `DrawSync` returns 0, and a `DrawOTag` after a `PutDrawEnv` simply sees the
new state. The original is not synchronous when its DMA channel is busy: it queues `DrawOTag` and `PutDrawEnv` behind the
running transfer and runs them in order later (measured in task pchle r2, "Measured record: a busy DMA" below). The GP0
words reach the GPU in the same order either way, so the HLE and the original draw the same pixels; what differs is when
(and the return values), and that is listed under "Documented differences".

Sources: psx-spx's GP0/GP1 command formats for every word emitted, the game's own use of the calls (`src/logo/main.c`),
and, for what psx-spx cannot say (structure layouts, defaults, the exact words and their order, the clamps), **what the
original library did in PCSX-Redux** when called with chosen arguments (task pchle r1, "Measured record" below). No public
documentation of the library's calls was read and the library's code is not transcribed or paraphrased: the HLE is fitted to
inputs and outputs. What the measurement did not reach is marked as such in the tables.

### Measured record (task pchle r1)

**Method** (`tools/pc/redux_libgpu.py`, `redux/libgpu_probe.lua`, `tools/pc/redux/libgpu_stub.{S,ld}`; `docs/emulator.md`,
"libgpu probe"): a stub of ours, assembled under `build/pc/libgpu/`, is loaded into RAM behind the game EXE (`ROCK_NEO.EXE` or
`SLUS_006.03`, so the library is the one linked into that EXE). Redux runs headless (`-no-ui -interpreter`, `nice -n 10`, own
process group, timeout). The EXE's own crt0 runs first and the stub takes over where crt0 would call the game's entry
function; its `_start` loops: it reads a mailbox (function address, six arguments), calls that **library function**, and goes idle. Lua writes the mailbox, one step at a time (4600 steps, about
3 s per EXE). What it records, per step: write breakpoints (`PCSX.addBreakpoint(..., "Write", 4, ...)`) on GP0/GP1
(0x1F801810/14) and on the DMA2/DMA6 MADR, BCR and CHCR registers; the written value is not handed to the callback, so the
script decodes the `sw` at the pc (RAM or the BIOS ROM) and reads its source register; when CHCR starts a linked-list
transfer the script walks the list in RAM, so a DMA'd packet is seen word by word; the return value; the cycles between call
and return; and byte dumps of the memory a step looks at (an environment before/after). Main's and LOGO's libraries behave
identically (the only difference is the BIOS gp0 address). The tool prints facts only (words, offsets, values) and keeps its
outputs under `build/`.

**The DMA controller, read by the CPU (task pchle r2).** Lua cannot read a hardware register, so the stub does: it reads DMA2
and DMA6 CHCR (`0x1F8010A8`, `0x1F8010E8`, I/O base `0x1F801000` + `0xA8` / `0xE8`) just before the call and just after the
return, and between steps it polls both until bit 24 (busy) clears before the next case starts (bounded; a `nowait` step skips
the wait on purpose, to call the next function with the transfer still running). The values go to the log as `entry` and `chcr`
lines, with the CPU cycle counter (`PCSX.getCPUCycles`) at the call, at every DMA register store, at the return and when the
step went idle. The polling addresses are checked, not assumed: a Read breakpoint on each CHCR address counts the stub's own
reads, and the count must be the stub's (2 + its polls, per channel) or the run fails; and the case `dma-duration`, a
`DrawOTag` of 4000 packets, must be seen busy after the call and at the first poll and idle after 329 polls, or the run fails
(`check_log`; both are tested without Redux in `tests/test_redux_libgpu.py`). An expired wait (a channel still busy after the
poll limit) fails the run too: the next cases would start on a busy DMA. (An earlier version of the stub added `0x10A8` to the
base and polled `0x1F8020A8`; the review caught it. Rerun with the right address, 4603 of the 4611 steps of the first run came
out identical in every logged word, pc, return value and memory byte; the 8 that differ are the busy-DMA steps, which were
redesigned, below. Nothing else depended on the wait.)

**Limits:** the BIOS is the BIOS Redux loaded (not recorded by this probe; on this machine most likely the retail SCPH-7001: `docs/emulator.md`, "Which BIOS Redux runs"), so whether the words the BIOS part of `ResetGraph` adds (`gp0 000976d0`, the first
GP1(04h)) are the retail BIOS's or OpenBIOS's is not recorded (the probe ran 2026-10-02, after `Scph7001.bin` was in place); GPUREAD replies are not logged; the game is not booted (the EXE is entered at its crt0 and
no game code runs); the controller's CHCR is read by the CPU at three points (before the call, after it, in the wait loop),
not at the instant of the library's own CHCR store (Lua cannot read it there), so "the previous transfer was still running
when X happened" below is arithmetic on the cycle stamps and the measured length of the same list, stated with its numbers;
VRAM contents are not compared here (that is `make pc-vram`'s job).

### Measured record: a busy DMA (task pchle r2)

The long list is 4000 one-word packets (`LISTA`, storage of its own; the environments and the second lists are elsewhere), cycle
counts are the CPU's (main's and LOGO's libraries give identical numbers). Started alone, its DMA2 transfer is busy for
**8034 cycles** (CHCR store to the first idle poll; 329 polls). Every case below has an identical control with nothing
outstanding.

| Call, with the long list running | Controller before / after the call | Measured | Idle control |
|---|---|---|---|
| `DrawSync(1)` | busy / busy | returns 1, twice in a row; returns 0 once idle | 0 |
| `DrawSync(0)` | busy / idle | **blocks**: 7483 cycles, returns 0, DMA2 idle at the return | 233 cycles |
| `DrawOTag(ot)` | busy / busy | **does not run its list in the call**: returns 1, 555 cycles, no GP1 or DMA write inside; its GP1(04h) 2 and DMA2 start (MADR `ot`, the same list) come after the return, once the long list has finished (a further `DrawOTag` queued behind it returns 2) | returns 0, 426 cycles, GP1(04h) 2 and the DMA start inside the call (+339 cycles) |
| `PutDrawEnv(env)` | busy / busy | **queued, not restarting the DMA**: returns `env` after 2106 cycles with no GP1 or DMA write inside; the packet in `env + 0x1C` is built as usual (same bytes as the control) and **copied into a ring buffer inside the library**, and GP1(04h) 2 and DMA2 (MADR the copy, 9 words, BCR 0, CHCR 01000401h) come after the return: 10106 cycles after the long list's start, 2072 cycles after it ended | 1282 cycles, GP1(04h) 2 and DMA2 start (MADR `env + 0x1C`) inside the call, +1013 cycles |
| `PutDispEnv(env)` | busy / busy | **not queued**: all four GP1 words in the call, 873 cycles, as when idle | 873 cycles |
| `DrawOTag`, `DrawOTag`, `PutDrawEnv`, then `DrawSync(1)`, then `DrawSync(0)` | busy throughout | the calls return 1, 2 and `env`; `DrawSync(1)` returns 3; `DrawSync(0)` runs the three in call order inside itself (GP1(04h) 2 and a DMA2 start each, the environment's from its ring-buffer copy) and returns 0 with DMA2 idle (8319 cycles) | 133 / 233 cycles |

So the original keeps a queue: while DMA2 is busy a `DrawOTag` or `PutDrawEnv` is entered into it and returns at once, and the
entries are started one after another when the running transfer is over (seen after the return while the stub polled, and
inside `DrawSync(0)`; what triggers the start is not examined, only that the log shows it after the transfer's end). The GP0 stream the GPU sees is the same ordered stream as when each call acts at once; the display
environment (GP1) is the exception, since `PutDispEnv` is not queued and so takes effect before drawing queued earlier.
The r1 record drew three conclusions from whole-call cycle counts taken with an ineffective wait: that `PutDrawEnv` restarted a
busy DMA, that `DrawOTag` waited for a busy DMA, and that `DrawSync(0)` blocked. The controller's own state corrects the first
two (both queue) and confirms the third (busy at the entry, idle at the return, 7483 against 233 cycles).

### Layout facts (`DRAWENV`, `DISPENV`, `DR_ENV`): measured

Fed distinctive values, `SetDefDrawEnv`/`SetDefDispEnv` and `PutDrawEnv`/`PutDispEnv` fix the fields. All agree with the game's
own accesses (`LogoBuf`: `DISPENV` at `buf`, `DRAWENV` at `buf + 0x14`; the halfword at `buf + 0xA` is `DISPENV.screen.y`, and
the six bytes at `DRAWENV + 0x16..0x1B` are `dtd`, `dfe`, `isbg`, `r0`, `g0`, `b0`, the third being the one set to 1).

| Struct | Offsets |
|---|---|
| `DRAWENV` (92) | `clip` 0, `ofs` 8, `tw` 0xC, `tpage` (u16) 0x14, `dtd` 0x16, `dfe` 0x17, `isbg` 0x18, `r0`/`g0`/`b0` 0x19..0x1B, `dr_env` 0x1C |
| `DISPENV` (20) | `disp` 0, `screen` 8..0xF, `isinter` 0x10, `isrgb24` 0x11, `pad0`/`pad1` 0x12..0x13 |
| `DR_ENV` | the tag at 0x1C, then the packet; the library writes at most the tag plus 9 words (six state words and, with `isbg`, three more) |

`DR_ENV`'s declared capacity (tag + 15 words, total 92) is unchanged: the measurement shows only that 9 words are used,
not how many the original struct reserves (the 92 comes from the game's `LogoBuf`).

### Calls

"HLE change" says whether the measurement corrected `libgpu.c`. "Measured" is what the original library did.

| Call | Question | Measured | HLE change |
|---|---|---|---|
| `ClearOTag(ot, n)` | direction, entry contents, terminator, return | forward, `ot[i]` links to `ot[i + 1]`, length 0; the last entry links to a library-owned 5-word terminator in RAM (tag with length 4 and the end link, then four zero words); returns `&ot[n - 1]` | return value `&ot[n - 1]` added; terminator difference documented (inline end link kept; the GPU sees four NOPs fewer) |
| `ClearOTagR(ot, n)` | same | DMA channel 6 (MADR = `ot + 4(n - 1)`, BCR = n, CHCR 11000002h): `ot[i]` links to `ot[i - 1]`; entry 0 links to the same library terminator; returns `ot` | return value `ot` added; terminator as above |
| `DrawOTag(ot)` | words, return | idle: GP1(04h) 2, then the DMA2 linked list, inside the call; returns 0. Busy: queued behind the running transfer and returns 1 (a second one 2); see the busy-DMA table | GP1(04h) 2 added before the walk; the HLE is never busy, so it runs at once and keeps a `void` interface (the original's idle return of 0 is not reproduced: no current caller reads it) |
| `SetDefDrawEnv(env, x, y, w, h)` | memory image | writes only bytes 0..0x1B (`dr_env` untouched): clip = (x, y, w, h), ofs = (x, y), tw = 0, tpage 0x0A, dtd 1, dfe 1 when `h <= 256` (a 32-bit signed compare: h = -1 gives 1, h = 32768 gives 0), isbg and colour 0; returns `env` | yes: `dr_env` no longer zeroed, `dfe` rule, return value |
| `SetDefDispEnv(env, x, y, w, h)` | memory image | writes 0x14 bytes: disp = (x, y, w, h), all else 0 (`screen` is 0, not 256x240); returns `env` | yes: `screen` default 0 (0 reads as 256/240 in `PutDispEnv`), return value |
| `PutDrawEnv(env)` | words, order, port or DMA, queued? | builds the packet in `env + 0x1C` (tag length 6, or 9 with `isbg`; link 0xFFFFFF), sends GP1(04h) 2, starts DMA2 inside the call (MADR = `env + 0x1C`, BCR 0, CHCR 01000401h) when the DMA is idle; returns `env`. Word order: E3, E4, E5, E1, E2, E6, then the background. With the DMA busy it is queued (a copy of the packet, started later; see the busy-DMA table) | yes: order, E6 (always `E6000000`), clamps, return value, background rule (below) |
| `PutDrawEnv`, E3/E4 | clamps | E3 = clip top-left clamped to x 0..1023, y 0..511; E4 = (x + w - 1, y + h - 1) clamped the same way, the sum formed first in 16 bits (a negative sum is 0, one past 32767 wraps negative, so also 0) | yes |
| `PutDrawEnv`, E5 | offset | `(ofs.y & 7FFh) << 11 \| (ofs.x & 7FFh)` | no change needed beyond order |
| `PutDrawEnv`, E1/E2 | tpage, dtd/dfe, window | E1 = `(tpage & 9FFh) \| dtd << 9 \| dfe << 10` with dtd and dfe as booleans; E2 from `tw` per axis: mask = `(~(size - 1) & FFh) >> 3`, offset = `(pos & FFh) >> 3`, no special case for a size of 0 or a non-power-of-two | yes: no "no window when w or h is 0" special case |
| `PutDrawEnv`, `isbg` | fill or tile, position | with `isbg`: w' = clamp(w, 0, 1023), h' = clamp(h, 0, 511); a **fill** (02BBGGRRh) when `(clip.x & 3Fh) == 0 && (w' & 3Fh) == 0`, otherwise a **tile** (60BBGGRRh); the kind does not depend on `ofs`; a fill is at (clip.x, clip.y), a tile at (clip.x - ofs.x, clip.y - ofs.y) in 16 bits, so the offset puts it on the clip; size (h' << 16) \| w' | yes: tile case and positions (measured on a state after `ResetGraph(0)`; without the init the clamps differ) |
| `PutDrawEnv` while a DMA is busy | wait? restart? | neither: queued, returns at once, its transfer starts after the running one has ended (busy-DMA table: 10106 cycles after the long list's start, which took 8034) | **no** (HLE acts at once; "Documented differences") |
| `PutDispEnv(env)` | words | GP1(05h) = `(disp.y & 3FFh) << 10 \| (disp.x & 3FFh)` always; GP1(06h) X1 = clamp(608 + 10 * screen.x, 500, 3290), X2 = X1's unclamped sum + 10 * w (w = screen.w, 256 if 0), at least X1 + 80, at most 3290; GP1(07h) Y1 = clamp(16 + screen.y, 16, 256), Y2 = 16 + screen.y + h (h = screen.h, 240 if 0), at least Y1 + 2, at most 258; the X scale is independent of disp.w; GP1(08h): horizontal resolution by disp.w (< 281: 0, < 353: 1, < 401: 40h, < 561: 2, else 3; negative: 0), bit 2 for disp.h > 256, bit 4 for `isrgb24`, bit 5 for `isinter` or disp.h > 256, NTSC; returns `env`; any width is accepted (no error) | yes: all the numbers, odd widths no longer fatal, return value |
| `PutDispEnv` while a DMA is busy | queued? | not queued: the same GP1 words inside the call as when idle | no |
| `PutDispEnv`, repeat calls | change detection | the original skips unchanged words (06h and 07h together when either value changed; 08h when the disp rectangle or bytes 0x10..0x13 changed); 05h is always sent | **no** (all four every time; unobservable to a GPU nothing else touches) |
| `ResetGraph(mode)` | words per mode | `mode & 7` = 0 (also 8): GP1(00h), GP1(10h) 7 (version query), then GP0(E1003000h) when the version is 2; 5: GP1(00h) alone; every other mode (1, 2, 3, 4, 6, 7, 255, -1): GP1(02h), GP1(01h); each starts by writing DMA2 CHCR 401h | yes (was: mode 1 GP1(01h), else GP1(00h)) |
| `SetDispMask(mask)` | words | 0: GP1(03000001h); any nonzero (1, 2, -1): GP1(03000000h); the return value is garbage (the register holds 3) | no |
| `DrawSync(mode)` | return values | idle: 0 for mode 0 and mode 1. With the long list running: mode 1 returns 1 (3 with three entries queued behind it); mode 0 blocks until everything is done (7483 cycles; the queued entries run inside it, in order) and returns 0 | no (always idle here, returns 0) |
| `SetDrawMode(p, dfe, dtd, tpage, tw)` | NULL `tw`, non-power-of-two window | tag length 2: E1 as above, then E2 from `tw`, or `0` (a NOP) when `tw` is NULL; non-power-of-two sizes use the same formula | no change needed (as chosen), now measured |
| `SetDrawMove(p, rect, x, y)` | first word, length | words GP0(01000000h), 80000000h, source xy, destination xy, size wh, all verbatim; tag length 5, **0** when `w` or `h` is 0 (a negative one stays 5) | yes: length 0 for an empty rectangle |
| `SetDrawArea(p, rect)` | clamps | E3/E4 as in `PutDrawEnv`, same clamps and 16-bit sum | yes: clamps |
| `LoadImage(rect, p)` | empty rectangle, stream | an empty or negative rectangle emits nothing; otherwise GP1(04h) 0, GP0(01000000h), GP0(A0h), xy, wh, then n = ceil(w * h / 2) data words in memory order: the first n mod 16 one by one through GP0, the rest as DMA2 block transfers (BS 16 words, count n / 16, CHCR 01000201h) after GP1(04h) 2; a total of 16 words or more uses the DMA; the odd last word's upper half comes from the next halfword of memory (the GPU drops it) | yes: GP1(04h)/GP0(01h) framing; the data order is unchanged |
| `GetTPage` / `GetClut` | out-of-range masks | `tp & 3` << 7, `abr & 3` << 5, `(x >> 6) & Fh`, `y & 100h` gives 10h, `y & 200h` gives 800h; clut: `(x >> 4) & 3Fh \| (y & 3FFh) << 6` | no (already matched) |
| `StoreImage`, `MoveImage`, `ClearImage` | not called by the game | **not measured** | no |
| `SetSemiTrans`, `SetTile` | bits, length | none expected, not measured | no |

### Documented differences, and what is still open

* **Terminator object** (`ClearOTag`, `ClearOTagR`): the original ends a table in a 5-word library terminator, four GP0 NOPs
  reach the GPU; here the last entry holds the end link inline. The difference is in the GP0 stream only.
* **The queue behind a busy DMA** (`DrawOTag`, `PutDrawEnv`): the original queues them and runs them in order when the running
  transfer ends; the HLE runs each at once. The GP0 stream is the same ordered stream, so pixels agree. Observable
  differences: the original's `DrawOTag` returns 0 when idle and 1, 2, ... when queued, while the HLE's is `void` (it is never busy and no current caller reads the result); a queued `PutDrawEnv` transfers a copy of
  the packet (a later change to the struct cannot reach it: inferred from the copy, not tested), here the packet is sent at
  the call, so the same; `PutDispEnv` is not queued, so on the original the display environment can change before drawing
  queued earlier has run, and here it changes after it. Neither should change what is drawn (the GP0 order is the same;
  not compared in VRAM). If the game reads a `DrawOTag` return value (it would need a non-`void` HLE) or relies on the display switching mid-queue, the HLE
  would need a queue and a busy flag. No LOGO or main code path is known to call either while a transfer runs.
* **`PutDispEnv` change detection** is not modelled (all four words, every call).
* **`ResetGraph`**: the condition for GPU versions other than 2 is unmeasured; the BIOS part is whatever BIOS Redux loaded (probably SCPH-7001, not recorded), not a console's.
* **`DrawSync`** while busy (1, or the number queued, then 0 after the blocking `DrawSync(0)`) is a fact about the original
  that the HLE cannot show; it never sees a busy GPU.
* **GPUREAD** replies and **`StoreImage`/`MoveImage`/`ClearImage`** are unmeasured.
* The measured rules are fitted to the argument grids in `redux_libgpu.py` (4600 steps); a case outside the grid (extreme
  `ofs`, mixed odd widths) is covered only by the formula's fit.

`gpu_soft_display()` holds the result (nothing is presented yet).

## GTE

M6 task 8. **Part 1** wrote the core and the header from psx-spx only; **part 2** ("Measured against PCSX-Redux" below) measured
it with 60,001 vectors on PCSX-Redux and decided the [A] items of part 1, so the text below says **[M]** where a behaviour was
measured. `src/pc/gte/gte.c` (+ the private `gte_state.h`, in `libpcrt.a`) models the GTE: one register file of 32 data
and 32 control registers, every command psx-spx documents, the register-access quirks. `include/gte.h` is the only header game
code includes. Written from psx-spx only ("Geometry Transformation Engine (GTE)": GTE Overview, Registers, Saturation, Opcode
Summary, Coordinate / General Purpose / Color Calculation Commands, Division Inaccuracy); no other implementation was read
(`docs/legal.md`: not PCSX-Redux, Mednafen, DuckStation, PSn00bSDK, nor Sony's libgte/inline_c/gtemac/DMPSX). One instance,
no timing: a command takes effect at once, there are no load/store delay slots (a stated non-goal).

**`include/gte.h`, three forms.**
- *PS1* (`!VERSION_PC && !PERMUTER && !M2CTX`): `__asm__ volatile` that cc1 2.7.2 accepts: `gte_mtc2/ctc2(n, v)`,
  `gte_mfc2/cfc2(n)` (a statement expression), `gte_lwc2/swc2(n, ptr, off)` (`"memory"` clobber), `gte_cmd(imm25)` (`cop2`),
  and one macro per command (`gte_rtps` … `gte_gpl(sf)`, `gte_mvmva(sf, mx, v, cv, lm)`, the `gte_rtv0` … shorthand set), each
  expanding to the word `include/gte_macros.inc`'s `cop2op` builds (`fake << 20 | sf << 19 | mx << 17 | v << 15 | cv << 13 |
  lm << 10 | op`). **Measured:** cc1 and `as` leave the load-delay slot after `mfc2`/`cfc2` unfilled (the next instruction may use
  the result), so `gte_mfc2`/`gte_cfc2` carry their own `nop`; `gte_mfc2_nd`/`gte_cfc2_nd` are the variants without it, for
  code that fills the slot itself. The immediates are `"i"` operands: no register, no scheduling change.
- *PC* (`VERSION_PC`): `static inline` wrappers / macros calling `pc_gte_*` (`src/pc/gte/`), pointers as host `void *`.
- *M2CTX / PERMUTER*: no asm; calls to never-defined `gte_*_` functions, so m2c and pycparser see ordinary calls.

`tests/test_gte_identity.py` compiles a scratch file that uses every macro (all 256 MVMVA field combinations, every shorthand,
the register moves, `lwc2`/`swc2`, a use right after `mfc2`) through the real pipeline (`configure.cc_stages` / `gprobe.compile_c`)
at both `-G` settings (main 32, overlays and LOGO 0), disassembles it with `objdump`, and compares the emitted words with
words derived from psx-spx's field layout and the comments of `gte_macros.inc`; it also checks that the PS1 form is asm and the
PC form is calls, that the M2CTX/PERMUTER form parses with pycparser, and that the PC form passes `gcc -Wall -Wextra -Werror`.
It skips cleanly without the toolchain and writes only under a temp directory.

**Interface** (`gte_state.h`): `pc_gte_mfc2/mtc2(n[, v])`, `pc_gte_cfc2/ctc2(n[, v])`, `pc_gte_lwc2/swc2(n, addr)`,
`pc_gte_cmd(word)` (bits 0-24; the prefix in bits 25-31 is not looked at), `pc_gte_decode`, `pc_gte_reset`,
`pc_gte_get_regs(out[64])` / `pc_gte_set_regs(in[64])` (data 0..31 then control 0..31, as MFC2/CFC2 return them), the table
and division (`pc_gte_unr_table`, `pc_gte_divide`). `set_regs` writes each register without MTC2's side effects (no SXYP push,
no IRGB write into IR1..3; ORGB, LZCR ignored; FLAG's bit 31 recomputed). The vector comparison does not use it: it replays
every vector through `pc_gte_mtc2/ctc2/lwc2` like the game's own code (`build/pc/pc_gtetest --replay`).
The register file keeps each register as MFC2 returns it (16-bit signed sign-extended, SZ/OTZ zero-extended, packed pairs as two
halves); SXYP and IRGB/ORGB are derived on read, LZCR is stored when LZCS is written [M].

**Register quirks (psx-spx):** SXYP is a move-on-write FIFO window (a write shifts SXY2→SXY1→SXY0; a read is SXY2); the SZ FIFO is
four deep; IRGB writes IR1..3 = 5-bit fields × 80h, ORGB reads IR1..3 / 80h clamped to 0..1Fh, no flags; LZCR counts the leading
equal bits of LZCS (1..32); H reads back sign-extended but is used unsigned; RES1 is plain read/write; ORGB and LZCR are
read-only (MTC2 / LWC2 leave them alone), LZCR is computed when LZCS is written and is 0 until then [M]; OTZ (psx-spx labels it a
result register, "(R)") is nevertheless writable by MTC2 / LWC2, 16 bits zero-extended [M] (why that is within the fidelity rule: "Provisional
departures" below); FLAG writes are masked with 7FFFF000h and bit 31 is the OR of bits 30..23 and 18..13; the MVMVA garbage matrix
(mx = 3) and the far-colour bug (cv = 2: the result is only the last two products of each row; the flags are staged, assumption 8 below [M]).

**Commands:** RTPS, RTPT, NCLIP, OP, DPCS, DPCT, INTPL, MVMVA (every mx/v/cv), NCDS, NCDT, NCCS, NCCT, CDP, CC, NCS, NCT, SQR, DCPL, AVSZ3,
AVSZ4, GPF, GPL, with sf and lm. MAC0..MAC3 are signed 32-bit registers (psx-spx: "1,31,0"); IR1..3 and the colour FIFO come from that
32-bit value; the 44-bit overflow check (FLAG 30..25) is made after every addition of an accumulator, which wraps to 44 bits [M];
SZ3 (RTPS/RTPT) is the 44-bit total SAR 12, and SX2, SY2, IR0 and OTZ come from the full MAC0 total, which FLAG 16/15 checks against 32
bits [M]; IR/SZ/OTZ/SXY/IR0/colour saturation with their FLAG bits, IR3's "checked as if lm = 0" rule in RTPS/RTPT; RTPT's depth cue
(MAC0, IR0, FLAG 12) is the last vertex's only [M]. The fake command number (bits 20-24) is ignored.

**The division.** `n = min(1FFFFh, ((H << z) * d + 8000h) >> 16)`, with psx-spx's `unr_table` and its two Newton steps, overflow
(`H >= SZ3 * 2`, which includes `SZ3 = 0`) giving n = 1FFFFh and FLAG bit 17. The table is **generated at first use** from the closed
formula `max(0, (40000h / (i + 100h) + 1) / 2 - 101h)`, i = 0..100h (257 entries). *How it was checked:* once, outside the
repo, the 257 values of the table printed on psx-spx's page were parsed and compared with the formula's: all 257 equal (sum 25186,
32-bit FNV-1a D73341FFh; every 16th entry FFh E1h C6h AEh 99h 85h 73h 63h 54h 47h 3Ah 2Eh 24h 19h 10h 07h 00h). `pc-gtetest` re-checks
those properties (seven entries by hand, every 16th, the sum and the hash, monotonic non-increase) without carrying the table.

**Decided by psx-spx (not assumptions).** MAC1..3 and MAC0 are signed 32-bit registers, and IR1..3 / the colour FIFO are taken from
the 32-bit MAC value ("the 32bit MACn values divided by 16", "[IR1,IR2,IR3] = [MAC1,MAC2,MAC3]"): with sf = 0 a total that does not fit 32
bits wraps in MACn *before* IR is saturated (round 1 had kept the wider value; found in review; Redux agrees: the colour and MVMVA
families match). The IR3 flag rule of RTPS/RTPT (FLAG.22 checked as if lm = 0), the temporary IR of `MAC+(FC-MAC)*IR0` saturated as lm = 0,
and SQR's/OP's formulas are implemented as written.

**Provisional departures of part 1, as measured in part 2.**
- *Command 00h* (and every other unnamed number): psx-spx's opcode summary says of 00h only "N/A (modifies similar registers than
  RTPS...)", with no formula, and "N/A" for the others. The PC GTE is a no-op that leaves every register unchanged, FLAG included.
  **Measured:** Redux raises a ReservedInstruction exception for all 42 numbers and changes no register, so the registers agree and the
  exception is the only difference. A register file cannot raise a CPU exception and the game uses none of these numbers, so the no-op
  stays and the difference is acknowledged (`config/pc_gte_acknowledged.yaml`, class `UNNAMED op:cmd off-by-1`, 1800 vectors).
- *OTZ and MTC2:* **measured:** Redux accepts MTC2 / LWC2 to OTZ (16 bits, zero-extended), so the PC GTE now writes it [M]. This is the
  fidelity rule's "psx-spx is silent or vague" case, not an override of a definite statement: psx-spx's "(R)" role labels are not a
  reliable prohibition of software writes (FLAG is labelled "(R)" too, yet CTC2 writes it and psx-spx gives its write mask), and psx-spx
  never says that a write to OTZ is ignored. So the measured behaviour fills the gap; the earlier "OTZ is read-only" reading was part 1's
  assumption, not psx-spx's text. The vector harness needs no AVSZ3 trick to set OTZ any more, but the vectors still use that trick in
  their prelude so that the OTZ value is also reachable by a command.

**Assumptions [A], and what the vectors decided.**
1. *The 44-bit overflow check is made once on a command's total.* **Refuted.** The check is made after every addition of an accumulator,
   and the accumulator wraps to 44 bits at each step (`acc44`): TR*1000h, each product, the interpolation and the GP adds.
2. *MAC0-derived values come from the stored 32-bit MAC0.* **Refuted.** SX2, SY2, IR0 and OTZ come from the full MAC0 total; SZ3 and the
   IR3 flag come from the wrapped 44-bit MAC3 total SAR 12. MAC0 stores only its low 32 bits (FLAG 16/15 check the full total).
3. *"/ 10000h", "/ 1000h", "MAC / 16" are floor shifts.* **Confirmed.**
4. *MAC0 is checked once on the total.* **Confirmed.**
5. *FLAG is not reset by an unnamed command.* **Confirmed** (all 64 registers are unchanged).
6. *The power-on state is all zero.* **Confirmed, with one exception:** LZCR is a stored register that is computed when LZCS is written
   (so 0 at power-on, not 32). The PC GTE stores it likewise.
7. *LWC2 into SXYP pushes like MTC2.* **Confirmed.**
8. *The far-colour bug's flags are those of the full sum.* **Refuted.** It is staged: stage 1 is FC*1000h plus the first product (MAC
   overflow flags, and an IR flag-only check with lm = 0 always); the last two products are then added as MAC/IR normally.
9. *GPL with sf = 1 sets FLAG 30..25 on a 44-bit overflow.* **Confirmed** (the flags). The wrap to 44 bits that part 1 also assumed cannot be
   told from no wrap: the low 32 bits of the result are the same either way (a mutation without the wrap gives 0 differences); the code wraps.

Also measured: RTPT's depth cue (MAC0, IR0, FLAG 12 / 15 / 16) is the last vertex's only.

**Test** (`make pc-test`, `build/pc/pc_gtetest`, `src/pc/gtetest/`, no SDL3): every expected value is derived by hand in a comment from
psx-spx's formulas on small numbers: sign extension and the 32-bit registers, SXYP, IRGB/ORGB, LZCS/LZCR (11 cases), control registers,
FLAG masking and bit 31, LWC2/SWC2 through `ps1ram`, `get_regs`/`set_regs`, the table, nine divisions (including the overflow
path and the 20000h → 1FFFFh saturation case psx-spx quotes), RTPS (sf 0/1, FLAG, behind the camera, lm), RTPT, NCLIP (winding, overflow),
AVSZ3/4, the MVMVA grid (3 matrices × 4 vectors × 4 translations) and its details (cv = 2, mx = 3, saturation, 44-bit overflow), SQR, OP,
NCS/NCT/NCCS/NCCT/NCDS/NCDT/CC/CDP/DCPL/DPCS/DPCT/INTPL, GPF/GPL, and the 42 unnamed command numbers (no-ops, see above), the 32-bit cut of MACn on both sides (MVMVA, GPL; boundaries 7FFFFFFFh /
80000000h, sf = 0 and 1), OTZ as a writable register, LZCR as a stored register, and five hand-derived cases of what part 2 measured
(`test_measured`: the per-step 44-bit overflow, SZ3 from the 44-bit total, SX2 from the full MAC0, RTPT's last-vertex depth cue, the
cv = 2 stage-1 flags). The MVMVA grid asserts MAC1..3 and IR1..3 separately for each of its 48 combinations. One line,
`pc-gtetest: PASS (N checks)` (805 today) or `FAIL (...)`. This proves the code agrees with psx-spx as read and with what was measured; the comparison with Redux is `make pc-gte` below.

**Command words in the game.** One census, counted from the generated asm of the whole tree (main, LOGO and the 44 overlays; counts only,
every instruction line whose word is a COP2 command, i.e. bits 31..25 = 25h; data words that merely look like one are excluded):
**262 GTE command sites with 28 distinct command words**, exactly the vector generator's list (`GAME_WORDS`, 28 words). Sites by
mnemonic: `mvmva` 93, `rtps` 53, `rtpt` 32, `nclip` 25, `dpcs` 19, `avsz4` 11, `avsz3` 10, `op` 4, `sqr` 3 and one each of `gpf`, `ncs`,
`nct`, `ncds`, `ncdt`, `nccs`, `ncct`, `cdp`, `cc`, `dpct`, `intpl` and `dpcl` (the asm's mnemonic for command 29h, which the
generator and psx-spx call DCPL; the word is in `GAME_WORDS` as DCPL, and it sits in library code at 8007B368). Every word is a named command (no unnamed number occurs). Part 1's
"261 sites / 27 words" missed that one `dpcl` site; the earlier "33 distinct forms, 9 in game code and 24 in library code" split
was not re-derived and is dropped.

### Measured against PCSX-Redux (M6 task 8, part 2; `make pc-gte`)

`tools/pc/redux_gte.py` (needs `make redux`, no game data) compares the PC GTE with PCSX-Redux's, register by register.
`tools/pc/gte_vectors.py` makes the vectors from a seed (default seed 1, count 60000, plus one power-on vector: **60,001 vectors,
11,709,129 operations**; each vector from its own `random.Random("gte/<seed>/<plan>/<i>")`, so nothing is stored in the repo and the
plans do not reshuffle when `--count` changes). A vector loads every data and control register (FLAG last), reads all 64 back, runs its
script (a command, MTC2/CTC2/MFC2/CFC2/LWC2/SWC2 operations) and reads all 64 back again. **Where the comparison looks:** the full
64-register snapshots are taken at two points per vector, **before the script** (right after the load: what the access path produced, class
segment `pre`) and **after the script** (`post`); there is no snapshot between the script's operations. Inside the script
(segment `op`) only what an operation returns is compared: an MFC2/CFC2/SWC2 returns the one register (or word) it names, an
MTC2/CTC2/LWC2 returns 0 and a command returns the number of exceptions it raised (0, or 1 for an unnamed number). So a difference that
appears in the middle of a chain and is overwritten by a later command before the `post` snapshot is invisible, unless the script reads
it. A
prelude sets OTZ with an AVSZ3. There is no reset between vectors, but every register is overwritten at the start of each, so a vector
does not depend on the one before.
Per family: AVSZ3 1823, AVSZ4 1775, CC 1693, CDP 1694, CHAIN 1800 (command sequences), DCPL 1685, DPCS 1680, DPCT 1689, GPF 1996, GPL 1886,
INTPL 1696, **MVMVA 11442 (all 256 sf/lm/mx/v/cv combinations; the default run has 39 to 213 vectors per combination, 39 the minimum)**, NCCS 1686, NCCT 1686, NCDS 1707, NCDT 1694,
NCLIP 1952, NCS 1702, NCT 1696, OP 1760, POWERON 1, REGS 7200 (round trips and quirks of all 64 registers), RTPS 2402, RTPT 2099,
SQR 1757, UNNAMED 1800 (all 42 numbers, 00h included). Inputs: random, boundary-biased (7FFFh/8000h, 7FFFFFFFh, powers of two), the 28 command
words the game uses, and aimed ones (44-bit partial sums, MAC0 beyond 32 bits, the division at its limits, tiny and zero values, FLAG preloaded).

**How Redux is driven.** Our own PS-X EXE (`tools/pc/redux/gte_player.S`) executes the stream of instruction words (the real MTC2/CTC2/
MFC2/CFC2/LWC2/SWC2/COP2 encodings) in a RAM slot reached through the uncached alias, interrupts off, CU2 on; `redux/gte_vectors.lua`
hands it batches and writes each result word to `build/pc/gte/`. Redux's CP2 is never read from Lua. Redux raises a ReservedInstruction
exception for an unnamed command number and pauses; the guest's handler steps over the instruction, a Lua listener resumes the emulator
and `smoke.run_group(..., ignore_re=...)` does not count those lines as failures. The PC side is `build/pc/pc_gtetest --replay IN OUT`
(`src/pc/gtetest/replay.c`), which replays the same stream through `pc_gte_mtc2/ctc2/mfc2/cfc2/lwc2/swc2/cmd`.

**Fidelity rule** (user ruling 2026-10-02, as for the GPU): psx-spx first; where psx-spx is silent or vague, copy what Redux measurably does
and write it down as [M]; where Redux contradicts what psx-spx definitely states, keep psx-spx and list the class in
`config/pc_gte_acknowledged.yaml` with the psx-spx statement and the reason. Redux's source was not read (GPL): its behaviour comes only
from the vectors.

**Result:** `pc-gte: 60001 vectors, 58201 match, 1800 acknowledged, 0 unexpected`; seeds 2 and 3 give the same split. Time: Redux (interpreter)
23.9 s for the 11.7 million operations, the PC replay 0.2 s, the whole `make pc-gte` run about 38 s plus the `pc_gtetest` build. The outcome of each [A] item
is in the list above; the behaviours measured are marked [M] in `src/pc/gte/gte.c` and in the sections above.

**Acknowledged** (1 class): `UNNAMED op:cmd off-by-1`, 1800 vectors: Redux fires a ReservedInstruction CPU exception for every unnamed
command number (00h and the 41 others); the registers agree (nothing changes in either), only the exception differs. psx-spx lists 00h as
"N/A (modifies similar registers than RTPS...)" and the rest as "N/A" and mentions no exception; a register file cannot raise one, and
the game does not use these numbers.

**Is the vector set sensitive?** Mutation checks (done outside the repo): reverting one measured behaviour in `gte.c` at a time and re-judging
with `--reuse-redux` (about 15 s each, the rebuild included) gives U > 0 for each of: no 44-bit check after each step (3069 unexpected vectors), no wrap
to 44 bits (854), SZ3 from the low 32 bits of the total (566), truncating instead of floor shifts for SX2 (903), IR0 (203) and OTZ (279), MAC0 also
checked on its first product (65), the far-colour bug's flags from the full sum (531), no SXYP push by LWC2 (363), OTZ read-only (610), the depth
cue of every RTPT vertex (82), FLAG reset by an unnamed command (1365 unexpected, and the acknowledged count falls to 435). Two mutations gave 0:
GPL without the 44-bit wrap and SZ3 as a 32-bit cast of the already shifted total; both are equivalent (the result differs in no observable bit).

**Re-judging after a change of `src/pc/gte/`:** `make pc-gte` once, then `.venv/bin/python tools/pc/redux_gte.py --reuse-redux`. The runner
rebuilds the replay program itself before it judges (`nice -n 19 ninja -j3 build/pc/pc_gtetest` through `build/pc/build.ninja`, which
`make pc-gte`'s `configure_pc.py` step writes; a `--replay FILE` of your own is used as it is), so the edit is always the code under test. The Redux
results are kept in `build/pc/gte/redux.out` with `redux.meta.json`, which records the **identity of the reference that produced them**:
the Redux binary (resolved path, SHA-256, commit), the guest (SHA-256 of the built EXE and its symbols), the Lua driver (SHA-256, batch
size), the execution flags, and the stream (SHA-1, operation and vector counts, seed, count, families, SHA-256 of the generator),
plus the SHA-256 of the results. `--reuse-redux` reuses them only when every part equals the current one; any difference (another
`--redux`, a rebuilt or updated Redux, a changed `gte_player.S`, `gte_vectors.lua`, generator or flag, other vectors, damaged results) is a
fresh Redux run, with an `info:` line naming the first difference (this was chosen over exit 2: a stale cache never blocks a run, it
just costs the 24 s). A reused run says `reused: made <time> by Redux <commit> (binary sha256 ...)`, and the last line names that recorded
commit. A fresh run removes the old pair before it writes the new results and writes the metadata last. Judging from kept results takes
about 15 s (regenerating the 11.7 million operations takes 13 s, hashing the Redux binary 0.2 s); `--explain SUBSTR` shows the differing words of the first vectors of a class.

**What the tool writes, and where.** `vectors.bin`, `ours.out`, `redux.out`, `redux.meta.json`, `--log` and the scratch directory
(`build/pc/gte-work/`) are each checked before the first write or subprocess: inside `build/` (lexically and resolved), no symbolic link
at the path or any directory below `build/` on the way, and no second hard link on an existing file; files are opened with
`O_NOFOLLOW`. Otherwise exit 2 with a one-line message. Any `OSError` of the setup or the I/O (an unwritable output or scratch directory, an
unreadable kept file, a full disk) is likewise `pc-gte: setup error: ...`, exit 2, with the scratch directory removed and the Redux process
group stopped.

## CD layer

M6 task 9, part 1 (task `pccd` r1): the disc image reader, the libcd HLE the game calls, a self-test on a synthetic image and M6 exit
test 3. Part 2 is the XA-ADPCM decoder and its audio stream (exit test 4); part 3 (task `pccdredux` r1) measured the original libcd in
PCSX-Redux and fitted the model to it (the way `tools/pc/redux_libgpu.py` did for libgpu), and its fix round (task `pccdredux` r2) made the model
re-entrant and put psx-spx back where Redux contradicts it: "Measured record" below says what was measured and what changed, and the sections
above it describe the model as it is now, with `[R]` marking a measured behaviour. **The rule for the two sources:** where psx-spx is definite the
model follows it, and a contradicting Redux result is a recorded kept deviation (list below); where psx-spx is silent the model takes Redux's value.

**Sources (legal).** The drive's behaviour comes only from psx-spx ("CDROM Controller": the status code, the command and response tables,
the interrupt numbers INT1–INT5, Setmode, Setfilter; "CDROM Sector Encoding" and "CDROM XA Audio ADPCM" for the sector layout and the audio
sectors; "CDROM File Formats" for the CUE sheet); the libcd API level (what `CdControl`/`CdSync` and the callbacks take and return) from
psx-spx plus the game's own use of the calls (`src/main/game_80017618.c`); ISO 9660 from ECMA-119. Where those do not settle a behaviour it
is an [A] choice, marked where it is made and listed below. No other implementation, no Sony header or library was read. The code cites the
psx-spx section for each behaviour.

### Sources in the tree

| File | What |
|---|---|
| `src/pc/cd/cd_image.{h,c}` | CUE parser (strict: one `FILE "x" BINARY`, one `TRACK 01 MODE2/2352`, one `INDEX 01 00:00:00`, `REM` and blank lines; anything else is an error naming the line), raw 2352-byte sector read by LBA, MSF/LBA with the 150-sector pregap (LBA = (MM·60 + SS)·75 + FF − 150), BCD helpers |
| `src/pc/cd/cd_model.h` | every model number, one table, each marked [P] (psx-spx), [R] (measured in Redux) or [A] |
| `tools/pc/redux_libcd.py`, `redux/libcd_probe.lua`, `tools/pc/redux/libcd_stub.{S,ld}`, `tests/test_redux_libcd.py` | the libcd probe (part 3; `docs/emulator.md`, "libcd probe"; "Measured record" below) |
| `src/pc/cd/cd_drive.{h,c}` | the drive model and the host API (`pc_cd_open_image`, `pc_cd_advance`, `pc_cd_set_xa_sink`, `pc_cd_get_stats`, `pc_cd_get_mix`) |
| `src/pc/psyq/libcd.c` | the 11 libcd calls, thin wrappers over `pc_cd_drive_*` with the signatures of `include/psyq/libcd.h` |
| `src/pc/cd/cd_iso.{h,c}` | `pc_cd_hle_read` (the game's read pattern through the libcd calls) and `pc_cd_iso_find` (ISO 9660: PVD at LBA 16, root directory, a name without its `;1` version) |
| `src/pc/cd/sha1.{h,c}` | SHA-1 from FIPS 180-4 (the test vectors are in `pc_cdtest`) |
| `src/pc/cdtest/cdtest.c` | `pc_cdtest`, `make pc-test` |
| `src/pc/cdcheck/cdcheck.c`, `tools/pc/cd_check.py` | exit test 3, `make pc-cd` |
| `src/pc/cd/xa.{h,c}` | the XA-ADPCM decoder, the CdMix matrix and the adapter for `pc_cd_set_xa_sink` (part 2, "XA" below); in `libpcrt.a` |
| `tools/pc/xa_ref.py` | the Python reference decoder (stdlib only), written from psx-spx alone before the C one |
| `src/pc/xatest/xatest.c`, `tests/test_xa_ref.py` | `pc_xatest` (`make pc-test`) and the reference's hand-vector tests |
| `src/pc/xacheck/xacheck.c`, `tools/pc/xa_check.py`, `tests/test_xa_check.py` | exit test 4, `make pc-xa` |
| `src/pc/xaplay/xaplay.c`, `src/pc/cd/xa_pace.{c,h}` | `pc_xaplay`: one stream through the CD layer, the decoder, CdMix and an SDL3 audio stream (the listen); the pacing loops and their progress watchdog, apart from SDL so `pc_xatest` can drive them with a simulated clock |

### What the game uses (the inventory; the scope of the HLE)

Counted at call sites in the matching build's code (static, so a call through a wrapper counts once at the wrapper's call sites):

* **libcd calls from game code:** exactly the 11 in `docs/psyq.md`: `CdInit` (main 1 site, LOGO 1), `CdReset` (main 1, LOGO 2; argument 0 at every site seen statically), `CdSync` (main 2 sites, LOGO 2: the two spin loops of the retry wrappers; **every call is `CdSync(1, result)`**, the polling
  mode; `CdSync(0)` is never called by the game), `CdSyncCallback` (main 10, LOGO 3), `CdReadyCallback` (main 9, LOGO 5), `CdControl` (main 1 site: `Cd_control_retry`;
  LOGO 1), `CdControlB` (main 1: `Cd_control_b_retry`; LOGO 1), `CdMix` (main 2, LOGO 1: `func_80011830`; volumes in a local block), `CdGetSector` (main 5, LOGO 1), `CdIntToPos` (main 4,
  LOGO 1: `func_80011940`), `CdPosToInt` (main 3, LOGO 0). `CdControlF`, `CdRead`, `CdReadSync`, `CdSetDebug` and the rest are not called from game code.
  (The library's own functions call each other; those are not game calls and not HLE'd: the HLE replaces the API.)
* **Commands through the retry wrappers** (command code in `a0`, found by the `li` before the call; main `Cd_control_retry` 7 sites, `Cd_control_b_retry` 10 sites,
  LOGO 7 sites in its three small wrappers): `Pause` 0x09 (main 6 sites via `CdControl`, LOGO 1), `SeekP` 0x16 (main 1: `Cd_state_seek`, which `docs/naming.md` and the first inventory called SeekL; psx-spx has SeekL at 0x15 and SeekP at 0x16, and the byte the game sends is 0x16, so the model's command is SeekP), `Setfilter` 0x0D (main 1, LOGO 1),
  `Setloc` 0x02 (main 2, LOGO 1), `ReadN` 0x06 (main 2), `ReadS` 0x1B (main 1, LOGO 1), `GetlocP` 0x11 (main 1), `Getstat` 0x01 (main 1), `Setmode` 0x0E (main:
  `Cd_loader_init` 1 direct site with a parameter from data, plus `Cd_set_mode` called with **0xA0 twice and 0xC8 once**; LOGO: the same wrapper with 0xC8 once, a direct
  site twice). `Init` 0x0A is not sent by `CdControl`; it is `CdInit`/`CdReset`'s. The model implements exactly these nine and Init; **any other command code is a loud
  failure** (the message names the code), as is a command given parameters it needs and does not get.
* **Setmode values seen:** 0xA0 (whole sectors 0x924, double speed), 0xC8 (double speed, XA-ADPCM, filter, 0x800 bytes); the direct sites pass a mode from data (not
  fixed in the code). The model decodes bits 3, 5, 6 and 7; bits 0, 1, 2, 4 are refused loudly (CDDA, auto-pause, report, ignore: nobody asks for them).
* **Callbacks installed:** `Cd_sync_cb`, `Cd_sync_cb_advance`, `Cd_ready_cb_buffer`, `Cd_ready_cb_ring` and NULL (to clear). The overlays make no direct libcd call: their 186 calls
  are to the main EXE's loader (`Cd_enqueue_*`, `Cd_is_busy`, `Cd_wait_idle`), which is C in `game_80017618.c` or still asm, and reaches this layer through the 11 calls.

### The model

One drive, no threads, no wall-clock. The `Drive` is a single static (`cd_drive.c`); `pc_cd_open_image()` attaches an image, `CdInit()` powers the drive on
(**`CdInit` without an image is a loud failure**, `no disc image`: the original would report a missing drive through the status byte, but a PC build
without a disc cannot go on, so this is not a state to emulate; the game's `while (CdInit() == 0)` loop would otherwise hang).

* **Time.** One tick = 1/9000 s, the smallest round number in which both sector periods and both video frame periods are whole: 75 sectors/s = 120 ticks, 150 sectors/s = 60
  ticks, one NTSC vsync = 150, one PAL vsync = 180. `pc_cd_advance(ticks)` is the only thing that moves the model; the virtual vsync clock (task 10, "Clock and pad") calls it (150
  ticks per frame) and is the drive's time hook (`pc_cd_set_time_hook`: the blocking calls spend their time through it, so it counts toward vblanks), the tests call it directly. It delivers in time order what falls due within the span (the command's responses and a read's sectors; on a tie the command
  first) and runs the callback of each: `CdSyncCallback` for the **last** response of a command (INT3 for the one-response commands, INT2 for Pause/SeekP/Init;
  Pause's INT3 does not call it: the loader's `Cd_sync_cb` expects `intr == 2` after Pause, and `Cd_sync_cb_advance` the INT2 after SeekP; [R] the library passes it
  the interrupt number **2 (CdlComplete) for every command that ends well**, also for the one-response ones, with that response's bytes; an INT5 is passed as 5),
  `CdReadyCallback` for a data sector (INT1, with `(1, [stat])`). Callbacks run from `pc_cd_advance`, and [R] from inside the blocking calls below, which call it. **The model is
  re-entrant** ([R] Q12, the original library's callbacks nest: the game's ready callbacks issue Pause): a callback may call `CdControl`, `CdControlB`, `CdSync` and the rest, and what falls due
  while that call waits, a nested callback included, is delivered inside it. A callback chain nested `PC_CD_NEST_LIMIT` (16) deep is a loud failure (a callback that keeps starting what calls the next
  one), not a stack overflow.
* **One command in flight, plus a read stream.** [R] `CdControl` and `CdControlB` **block**, as the original does (Q6): a command issued while another is in flight first waits for that one's
  last response (its callback runs inside the call), then is sent and waited for: `CdControl` until its first response, `CdControlB` until its last (Pause's and SeekP's INT2 and their callback come
  inside the call). Both return 1, never 0 (the game's `while (CdControl(...) == 0)` loops run once). A read (`ReadN`/`ReadS`) keeps going while later commands (`Pause`, `Getstat`…) run; `Pause` stops it.
  **From inside a callback** [R] (Q12) they work the same way: the first response (INT3) arrives while the callback is still running (a `CdControl(Pause)` in a ready callback returns 1 after about 1 tick), a sync
  callback that response completes runs nested, inside the call, and the command's later responses (Pause's INT2 and its sync callback) come after the outer callback has returned; no INT1 follows a Pause.
  **The `result` pointer** [R] (Q13): only the command's **first** response is written through it (the bytes of a Pause's or SeekP's INT2 go to the sync callback and to `CdSync`'s buffer, not to it), and the library has
  stored it by the time the call returns, so a caller's buffer need only outlive the call (an automatic array is safe, as is the loader's static `D_80098A98`). The model does the same (`cmd_result` is cleared once written).
* **`CdSync(1)`** returns 0 while a command is in flight (one poll quantum later), else [R] 2 (CdlComplete) for a command that ended well, also when none was ever sent, 5 after an error, with the result
  bytes copied out; `CdSync(0)` advances the model until the command completes (bounded: 30 s of model time, then a loud failure) and returns the same. Both work inside a callback ([R] Q12: `CdSync(1)` there returns 2 when the drive is idle).
* **Busy polls.** The game spins on `CdSync(1)` until it succeeds (`Cd_control_retry`). With no thread to move the model, a `CdSync(1)` that finds the drive busy
  advances it by `PC_CD_POLL_TICKS` before it returns; 1,000,000 of them in a row with nothing completing is a hang: loud failure (a poll inside a callback with a command in flight is the only way there,
  which the model's ordering never produces: the guard is defensive and has no test; the game's loops `while (CdSync(1) == 0)` in a ready callback find the drive idle).
* **Commands** (psx-spx, "CDROM Controller Command Summary"): `Getstat` (INT3, stat), `Setmode` (INT3; the mode is stored), `Setfilter` (INT3; file and channel stored),
  `Setloc` (INT3; BCD MM SS FF; an invalid BCD digit or a field out of range (SS > 59, FF > 74) is INT5 with (stat | 1, 0x10): psx-spx "Setloc" gives INT5(stat,10h)), `ReadN`/`ReadS` (INT3, then a sector every
  period: INT1 each), `Pause` (INT3 then INT2), `SeekP` (0x16, "Seek to Setloc's location in audio mode (using the Subchannel Q position data)": INT3 then INT2; "will stop any current or pending
  ReadN or ReadS"; the head stays at the target. The model has no subchannel, so it would not differ from SeekL (0x15), which is not modelled because nobody sends it: loud failure. The head goes to the Setloc
  position, or to the position the call passes: the game passes one (`Cd_state_seek`; the ring loader gives ReadN one), so a given position stands for a Setloc first [R] (SeekP Q3, ReadN/ReadS Q14), an invalid one INT5 [P] (Q7)), `GetlocP` (INT3 with the eight position bytes: track,
  index, relative MM SS FF, absolute MM SS FF, BCD; the position is the sector last read or sought to; [R] all zeros until a read (a ReadS with no Setloc included) or seek has given the head a position, then track 01 and **index 01** (psx-spx, "Subchannel Q": index 01 inside the track's data; **Redux says 00 when no read is running: a kept deviation**, Q8)),
  `Init` (INT3 then INT2; psx-spx "Init": "Sets mode=20h", so the mode becomes 0x20, the whole-sector view). The stat byte (psx-spx, status code, "only ONE of these bits can be set at a time (ie. Read/Play won't get set until after Seek completion)"): motor on (0x02) after Init, **seek (0x40) from SeekP's first response until
  its second, and during a read's implicit seek** (below), read (0x20) from the end of that seek until a Pause or SeekP, error (0x01) in INT5's first byte. [R] Redux never shows the seek bit (not in SeekP's responses, not in a read's), and the
  library holds every later command back until a SeekP is over, so the window cannot even be looked at (Q3, Q5): psx-spx is definite, so the model has the state and the bit, and the difference is a **kept deviation**. A `Getstat` in the window sees Seek.
* **Reads** (psx-spx, "Setloc, Read, Pause"). Three states: *explicitly sought* (Setloc given, not yet used), *reading*, *paused*. A `ReadN`/`ReadS` with an unprocessed Setloc reads from it (the Setloc is
  processed: it is not used again) after an **implicit seek**: the drive seeks there first and the status shows Seek, not Read, until the seek is over (psx-spx; **kept against Redux**, which shows Read in the first response, Q5). The seek ends with the
  first sector, which falls due `PC_CD_READ_FIRST_PERIODS` (2) sector periods after the first response (120 ticks, or 240 at single speed): [R] Redux's delay before the first sector is that at any distance (0 to 10^5 sectors, both directions) and for a Setloc to
  the sector the head is at, and it is the only duration Redux gives, so it is what the implicit seek lasts here (chosen because psx-spx gives no figure and Redux's value is the one measured; a console's seek time grows with the distance, the model's does not). Later sectors are one period apart (120 or 60 ticks); a Setloc and a `SeekP` are repositions, after which the
  **second sector comes `PC_CD_REPOSITION_PERIODS` (30) periods after the first** (1800 ticks at double speed). With no unprocessed Setloc: "if reading is already in progress then it just continues" (the sector
  deadlines do not move; the command only answers INT3), and "if reading was paused, then reading resumes at the most recently received sector (ie. returning that sector once another time)": Pause, then `ReadS`
  delivers the last sector again, then the next, the first `PC_CD_READ_FIRST_PERIODS` periods after the response and with no stall. **Redux contradicts both of those psx-spx statements** (a `ReadS` during a read restarts it, the
  first sector 2 periods after the new INT3 and the pending one dropped; a resumed read goes on with the *next* sector): psx-spx is definite, so the model keeps its rule, and the difference is recorded in Q5. After a
  `SeekP` the head is at its target and a `ReadS` reads from there ([R] confirmed). A `Pause` stops the read whatever its age, also during the implicit seek ([A]: psx-spx says it may fail with INT5 80h "during certain phases of a seek operation" without saying which, and Redux has no seek phase to try it in; the model cancels the read and the head stays at the target). A read past the end of the image, or into the
  150-sector pregap, is a **loud failure** (`sector N is past the end of the image (M sectors)`), never a short or empty sector.
* **What `CdGetSector` sees** (Setmode bit 5, psx-spx "CDROM Controller"): with it set the buffer is the 0x924 bytes from the header (sector offset 12: header 4 bytes, subheader 8, 2048
  data bytes, then 280 bytes the formula or the disc gives: EDC/ECC); with it clear the 0x800 data bytes from offset 24. `CdGetSector(dst, words)` copies `words × 4` bytes from the
  current position of that buffer and advances it; asking for more than is left, or when no sector is waiting, is a loud failure. (The game's ring takes the 12-byte header, then 0x200 words.) The buffer is the drive's CPU data buffer, separate from the scratch the drive reads each sector into: **only a sector delivered with INT1 replaces the buffer and resets its cursor**. A sector the ADPCM decoder takes (the XA sink), one the data path rejects (filtered out), a Pause, a SeekP, and a read that fails (past the end of the image, the pregap: a loud failure) leave the buffer, its length and its cursor as the last INT1 left them, so a `CdGetSector` still to come, or one that took only part of the sector, reads the sector it was announced for (psx-spx, "Data/ADPCM Sector Filtering/Delivery": ADPCM delivery is not the data FIFO). Only `CdInit`/`CdReset` empty it. Tested in `pc_cdtest` (`test_buffer_survives`: deferred and partial reads across filtered and sink sectors, no sink, Pause + SeekP, a failed read; expected bytes from the synthetic image's formula).
* **XA / sector delivery** (psx-spx "Data/ADPCM Sector Filtering/Delivery", "CDROM XA Audio ADPCM", Setmode bits 6 and 3, Setfilter), in psx-spx's order. An *audio+real-time* sector is a Mode 2 sector whose
  submode has both the audio and real-time bits (0x44). The ADPCM decoder takes it if Setmode bit 6 is set and, with the filter bit (3) set, the subheader's file and channel equal Setfilter's: it goes to the
  **XA sink**, not the data buffer, and raises no INT1 ([R] confirmed: Redux raises none for the sectors the decoder takes or drops, Q9). Otherwise the data path rejects it **whenever the filter is on**, whatever its file and channel (so Setmode 0x88 or 0xC8 with another file drops every
  audio+real-time sector, and 0x88, ADPCM off, drops all of them); with the filter off and bit 6 clear it is an ordinary data sector. **Redux contradicts that for bit 6 clear** (it raises INT1 for every audio+real-time sector, filter on or off, Q9); psx-spx's
  order is definite, so the model keeps it. Every other sector (Form 1 data, audio without the real-time bit) is delivered
  with INT1 whatever the filter says (psx-spx's first delivery attempt; its second attempt, which does check the file and channel, is not modelled: one INT1 per sector). Dropped sectors are counted
  (`xa_filtered_out`). The sink is `pc_cd_set_xa_sink(fn, user)`: `fn(const PcCdXaSector *, void *)` gets the LBA, file, channel, submode, coding and the whole raw sector (valid during the call); the default counts
  and drops. Part 2's decoder installs itself there. `pc_cd_get_stats` returns the counters (sectors read, data sectors, sink, filtered out, default drops).
* **`CdMix`** stores the four volumes (`pc_cd_get_mix` returns them; [R] val0..val3 are the controller's ATV0..ATV3, in that order, Q10); the XA path applies them (part 2). [R] `CdInit` and `CdReset(1)` store 0x80, 0, 0x80, 0 (a normal stereo mix), so the volumes are not zero after init. **`CdIntToPos`/`CdPosToInt`** are pure BCD MSF conversions of the absolute time
  (LBA + 150 frames); `CdIntToPos` of a position the BCD cannot hold (LBA < −150 or ≥ 449,850) is a loud failure.
* **`CdInit`, `CdReset(mode)`** [R] (Q4, Q10): `CdInit` and `CdReset` of either mode send the library's three commands Getstat, Init, Demute (INT3, INT3, INT2, INT3) and return 1 after the last response,
  `3 * PC_CD_ACK_TICKS + PC_CD_INIT_SECOND_TICKS` ticks (the model's 1093 against the 1097.6 measured: the library's own CPU time is not modelled). **What the three leave alone, and what they reset** (Q4, `drive_init_state` against `drive_power_on_state`
  in `cd_drive.c`; the power-on state of a freshly attached image is a separate thing from the Init sequence): [R] **the head's position and a Setloc still waiting survive all three** (GetlocP after a seek and then `CdReset(0)`, `CdReset(1)` or `CdInit` still answers
  the sector sought to, and a `ReadS` with no Setloc of its own reads from the pending one); they set the mode to 0x20 (psx-spx "Init": "Sets mode=20h, activates drive motor, Standby, abort all commands"), stop a read and a command in flight and empty the data buffer; [R] they drop the library's callbacks
  (`CdSyncCallback`/`CdReadyCallback` return 0 after `CdReset`; after `CdInit` the real library has defaults of its own, which the model, having none, reports as NULL). [A] the Setfilter values are left alone (psx-spx names only the mode; not measured).
  `CdInit` and `CdReset(1)` additionally store the volumes 0x80, 0, 0x80, 0; `CdReset(0)` leaves them. Only attaching an image (power-on) clears position, `head_valid`, filter and volumes.

### Time unit and latency table (`cd_model.h`)

| Constant | Ticks | Meaning | Status |
|---|---|---|---|
| `PC_CD_TICKS_PER_SECOND` | 9000 | the unit | |
| `PC_CD_SECTOR_TICKS_1X` / `_2X` | 120 / 60 | 75 / 150 sectors per second | [P] ([R]: Redux delivers at these periods) |
| `PC_CD_ACK_TICKS` | 1 | first response (INT3) after a command is issued: 3746 cycles = 1.0 tick, every command, every idle phase (Q1) | [R] (was [A] 14) |
| `PC_CD_PAUSE_SECOND_TICKS` | 2 | Pause's INT2 after its INT3: 7003 cycles = 1.86 ticks, in every state and at both speeds (Q2) | [R] (was [A] 270) |
| `PC_CD_SEEK_SECOND_TICKS` | 480 | SeekP's INT2 after its INT3: 1,806,341 cycles = 480.0 ticks for a target more than 16 sectors from the head, any distance (Q3) | [R] (was [A] 900) |
| `PC_CD_SEEK_NEAR_TICKS` / `_SECTORS` | 0 / 16 | ... within 16 sectors: about 750 cycles = 0.2 tick, taken as none (Q3) | [R] (new) |
| `PC_CD_INIT_SECOND_TICKS` | 1090 | Init's INT2 after its INT3: 4,100,040 cycles = 1089.5 ticks (Q4) | [R] (was [A] 1000) |
| `PC_CD_READ_FIRST_PERIODS` | 2 | sector periods from a read's first response to its first INT1, whatever the distance (Q5); with a Setloc pending this is the implicit seek, whose Seek status psx-spx has and Redux does not (kept deviation) | [R] duration (replaces `PC_CD_READ_SEEK_TICKS` [A] 450 and the one period), [P] state |
| `PC_CD_REPOSITION_PERIODS` | 30 | periods between the first and second sector after a reposition (a Setloc a read consumes, a SeekP) (Q5) | [R] (new) |
| `PC_CD_POLL_TICKS` | 1 | one busy `CdSync(1)` poll: 330 cycles = 0.09 tick on the library; 1 tick is the clock's smallest step (Q11) | [R] value, granularity [A] |
| `PC_CD_NEST_LIMIT` | 16 | callbacks nested this deep are a loud failure (the game's never nest more than two, Q12) | [A] (a model guard) |
| `PC_CD_POLL_LIMIT` | 1,000,000 | busy polls in a row before a loud failure | [A] (no way to measure: a model guard) |
| `PC_CD_WAIT_LIMIT_TICKS` | 270,000 | `CdSync(0)`, `CdControl` and `CdControlB` give up after 30 s of model time | [A] (a model guard; the longest command measured is 1100 ticks) |
| `PC_CD_MODE_AFTER_INIT` | 0x20 | the Setmode value after Init (psx-spx "Init": "Sets mode=20h") | [P] |
| `PC_CD_ERR_INVALID_ARG` | 0x10 | INT5's error byte for a bad Setloc (psx-spx "Setloc": INT5(stat,10h)); Redux answers INT3 instead (Q7), the model keeps psx-spx | [P] |

### Assumptions [A] that are left, and psx-spx rules kept against Redux

What psx-spx settles is [P] and cited in the code and above (Init's mode 0x20, Setloc's INT5(stat,10h), the Read/Pause/Setloc rules, the XA/data delivery order, the audio+real-time test with no Form 2 requirement,
SeekP = 0x16). Part 3 turned each of the twelve former [A] items into one of three outcomes (the per-item table is in "Measured record"):

* **Measured, the model changed to it [R]:** the latencies (former item 1; Q1-Q5), the library's return values and blocking (items 2-4 and 10; Q6), commands and nested callbacks from inside a callback (Q12), the `result` pointer taking the first response only (Q13), the busy-poll quantum's value (item 3; Q11), `GetlocP`'s state before any
  position (item 6; Q8), `CdInit`/`CdReset`'s sequence, time, volumes and what they leave alone (item 8; Q4, Q10), and the no-INT1 rule for sectors the decoder takes or the filter drops (item 5, first half; Q9).
* **Kept (Redux contradicts a definite psx-spx statement; the model keeps psx-spx), the full list:** (1) the Seek status bit: set from SeekP's first response to its second and during a read's implicit seek (Redux never shows it, Q3, Q5), the implicit seek itself with the first sector
  as its end and Redux's first-sector delay as its duration; (2) `GetlocP`'s index 01 whenever there is a position (Redux: 00 when no read runs, Q8); (3) a `ReadS` during a read just continues (Redux restarts it); (4) a resumed read repeats the last sector (Redux goes on with the next);
  (5) a Pause's first response still shows Read (psx-spx's Pause text; Redux's INT3 stat is 02 even while reading); (6) an invalid Setloc is INT5(stat,10h) (Redux answers INT3, Q7); (7) an audio+real-time sector is rejected whenever the filter is on and ADPCM off (Redux raises INT1 for it, Q9).
  Each is one `[R]` comment at the code and one row in "Measured record"; the tests pin the psx-spx behaviour and say so.
* **[A] new in r2:** a Pause during a read's implicit seek cancels the read (psx-spx allows INT5 80h in "certain phases", which are not given); the Setfilter values survive Init (psx-spx names only the mode; not measured); `PC_CD_NEST_LIMIT`.
* **Still open:** the model guards (`PC_CD_POLL_LIMIT`, `PC_CD_WAIT_LIMIT_TICKS`) are not behaviours of the library; Setmode bits 0, 1, 2 and 4 stay unsupported (item 7: nobody asks for them, so nothing was measured);
  `CdControl(SeekP|ReadN|ReadS, pos)` taking `pos` as an implied Setloc (item 9) is measured (Q3, Q14: the library sends Setloc then the command; the first sector is the position's) but the model's check of an invalid `pos` is psx-spx's INT5, as for Setloc (Q7), where Redux answers INT3 and carries on; Play and SeekL with a position are unsupported;
  the second data-delivery attempt (item 5, second half) was not looked for; SeekL (0x15) is not modelled; the first-response time of commands sent back to back (the library's Setloc + SeekP take 2.4 ticks, the
  model's 2) leaves 0.4 tick of library CPU time out; Redux's **seek threshold** is known to a sector (16 near, 17 far) from one base only (20000), not from several positions on the disc; the XA decoder's [A] 1-6 below
  (Lua cannot capture the SPU's input, so the decoder's output cannot be compared with Redux's). The stat byte's seek bit is a psx-spx statement the probe could not test through the library (Q3; the model keeps it, above).

### Measured record (task pccdredux r1, corrected and extended in r2, r3 and r4)

**Method** (`tools/pc/redux_libcd.py`, `redux/libcd_probe.lua`, `tools/pc/redux/libcd_stub.{S,ld}`; `docs/emulator.md`, "libcd probe"): the library is the game's own, linked into the built `ROCK_NEO.EXE` (byte-identical to the original; main
and LOGO link the same calls), run as a **black box**: nothing of its code was read, copied or paraphrased, and no Redux source was read. Redux (commit `6a5223a169b6fff6001128f505c5906f586a424d`; headless, `-interpreter -softgpu`, BIOS not recorded (probably SCPH-7001: `docs/emulator.md`, "Which BIOS Redux runs"), `nice -n 10`, own process
group) boots the EXE with the disc image `build/us/MML.cue` in the drive (the rebuilt image; the original CHD's BIN was not touched); the EXE's crt0 runs and, at the function crt0 calls, Lua loads a stub of ours into RAM
(0x801E0000) that calls **one library function per step** with the arguments the Lua side puts in a mailbox (768 steps in 17 cases, the init steps and the always-run `ctrl` controls, about 60 s). Lua logs, with the CPU cycle counter (33,868,800 per second; one model tick = 3763.2 cycles):
every CPU store to and load from the controller's four ports (`0x1F801800..3`, with the register index last written: commands and parameters, the interrupt flag reads and response bytes, the acknowledge, the volume stores), the library's
callbacks (their interrupt number and the 8 result bytes at `a1`), each call's return value and cycle count, memory the case asked to see (a result buffer filled with 0xA5 before the call) and, after the ready callback's `CdGetSector`, **where the bytes
that landed lie in the raw image** (LBA delta, byte offset, matching length: offsets and counts only, never sector data). Only facts are printed (cycles, ticks, stat bytes, LBAs, counts); the raw log stays under `build/pc/libcd/`.
**Limits:** Redux's CD controller is an emulation with its own timing, not the hardware's; where psx-spx gives only rough figures the model takes Redux's numbers (the task's rule), and they may differ from a console (the first response is 1 tick = 0.11 ms here); the BIOS is the BIOS Redux loaded (not recorded by this probe; on this machine most likely the retail SCPH-7001: `docs/emulator.md`, "Which BIOS Redux runs"); the
game's code is not run (the EXE is entered at its crt0 and the stub calls the library directly); the XA decoder and the SPU output are not observable from Lua (so XA [A] 1-6 stay open); and the figures are from one image (the retail disc) at a handful of positions. Each latency is a mean of several samples (the three
samples of Q1 differ in idle phase by 0-40,000 cycles and agree to the cycle, so the figures are properties of the emulation, not noise).

| Q | Question (old [A]) | Measured | Model change |
|---|---|---|---|
| Q1 | first response (INT3) time, [A] 1 | 3746 cycles = 1.0 tick after the command byte's write, for every command (Getstat, Setmode, Setfilter, Setloc, GetlocP, Pause idle and reading, SeekP, ReadN, ReadS, Init), three idle phases; the sync callback runs about 0.1 tick later, inside the call; the call returns after about 5.5 k cycles | yes: `PC_CD_ACK_TICKS` 14 -> 1 |
| Q2 | Pause's INT2 time, [A] 1 | 7003 cycles = 1.86 ticks after its INT3 in every state (idle, paused, reading; 1x and 2x); the INT3's stat is 02 even while reading (kept: psx-spx's Pause text says the first response still shows the read) | yes: `PC_CD_PAUSE_SECOND_TICKS` 270 -> 2 |
| Q3 | SeekP's INT2 time, [A] 1, 11 | 1,806,341 cycles = 480.0 ticks after its INT3 for distances of 17 sectors and more, forward or back, up to 200,000 (the same value at every distance); 0 to 16 sectors: about 750 cycles = 0.2 tick (the threshold 16/17 measured at base LBA 20000, 15 distances from 10 to 30, both directions); the stat is 02 in both responses (no Seek bit: psx-spx has one, the model keeps it, see "Kept" above) and the head is at the target (GetlocP) afterwards. `CdControl(SeekP, pos)` sends Setloc (INT3), then SeekP (INT3) 1.4 ticks later | yes: `PC_CD_SEEK_SECOND_TICKS` 900 -> 480, near case (`PC_CD_SEEK_NEAR_*`), SeekP-with-position takes 2 ack times; **r2: the Seek status (psx-spx) is back, from SeekP's first response to its second; Redux's lack of it is a kept deviation** |
| Q4 | Init's INT2, `CdInit`'s and `CdReset`'s time, [A] 1, 8 | Init's INT2 4,100,040 cycles = 1089.5 ticks after its INT3. `CdInit`, `CdReset(0)` and `CdReset(1)` all send Getstat (01), Init (0A), Demute (0C): INT3, INT3, INT2, INT3, and return 1 after 4,130,286 cycles = 1097.6 ticks | yes: `PC_CD_INIT_SECOND_TICKS` 1000 -> 1090; `CdReset(0)` now takes the Init time; `CdInit` = Getstat + Init + Demute. **r1 said the three also reset the position; that was wrong (the r1 probe never looked, a drive state it never set up): r2's `resetstate` case (seek to 5000, a Setloc to 70000 left pending, then CdReset(0), CdReset(1), CdInit; GetlocP, then a ReadS with no Setloc, its first sector's header located in the image) shows all three keep the head's position (GetlocP `01 00 01 06 50 01 08 50`: LBA 5000, as before) and the pending Setloc (the read starts at LBA 70000), reset the mode to 0x20 (single speed: the first INT1 241 ticks after the INT3 although Setmode 0xA0, double speed, was set before), and drop the callbacks (`CdReset`: both 0; `CdInit`: the library's defaults). The volumes are stored by `CdInit` and `CdReset(1)` only; the Setfilter values were not looked at.** The model: `CdInit`/`CdReset` keep position, `head_valid` and the pending Setloc |
| Q5 | reads: implicit seek, first-sector delay, stall, resume, restart, [A] 1, 11, 12 | no Seek status and no seek time at any distance (Setloc 0, 1, 2, 10, 100, 1000, 10^4, 10^5 sectors, both directions, both speeds): the INT3's stat is 22 at once; the first INT1 comes **2 sector periods after the INT3** (120 ticks at 2x, 240 at 1x) and later ones 1 period apart; after **every reposition** (a Setloc a read consumes, even to the sector the head is at; a SeekP then a ReadS) the second sector comes **30 periods** after the first (1800 / 3600 ticks), the same for all distances; reads resumed from a pause have no stall. Pause then ReadS (no Setloc) goes on with the **next** sector (172 delivered, then 173); a ReadS during a read **restarts** it (INT3, the first INT1 2 periods later, no stall, the pending deadline dropped); ReadS after SeekP reads from the seek target (172 first); a Pause just after a read's INT3 gives INT3, INT2 1.9 ticks later and no sector, GetlocP then shows the target | yes: `PC_CD_READ_SEEK_TICKS` removed, `PC_CD_READ_FIRST_PERIODS` 2, `PC_CD_REPOSITION_PERIODS` 30; **r2: psx-spx has the implicit seek and its Seek status (definite), so they are back**: the state is psx-spx's, its duration is Redux's delay before the first sector (the only figure there is; chosen over the old [A] 450 ticks because it is measured and distance-independent in Redux), and Redux's Read-at-once is a kept deviation; **kept against Redux** (psx-spx definite): a ReadS during a read just continues, and a resumed read repeats the last sector (Redux: restarts, and goes on with the next); [A] 11 (Pause in the implicit seek) stays [A]: the model cancels the read, Redux has no seek phase to try it in |
| Q6 | library return values and callbacks, [A] 2, 4, 10 | `CdControl` **blocks**: it returns 1 after the command's INT3 (the callback ran inside); issued while a command is in flight it first waits for that command's INT2 and callback (Getstat during a SeekP took 1,709,774 cycles = 454 ticks), and returned 1 in every test (never 0); `CdControlB` blocks until the command's **last** response (SeekP: 1,817,267 cycles; Pause: 12,411) and returns 1; `CdSync(1)` returns 0 while a command is in flight (about 330 cycles a poll) and 2 after, also when idle; `CdSync(0)` blocks and returns 2. The sync callback is called with **intr 2 for every command that ended well**, also for those that end with an INT3, with the INT3's result bytes, once, at the last response (never at Pause's, SeekP's or Init's INT3); the ready callback with intr 1 and `(stat, 0, ...)` (`22 00` while reading) | yes: `CdControl`/`CdControlB` block as above and never return 0; callbacks get 2; `CdSync` returns 2. **r1 made a call inside a callback a loud failure; Redux shows it works (Q12), r2 removed that** |
| Q7 | Setloc with invalid arguments, [A] (INT5 code) | accepted with a plain INT3 (stat 02): bad BCD digits (A0, 1A), seconds 60 and 99:59:74; the library always sends 3 bytes, so a short parameter list was not tested | none: **kept** psx-spx's INT5(stat,10h) (recorded) |
| Q8 | GetlocP, [A] 6 | 8 bytes: all zero before any position (after init); after a read or seek (or Pause): track 01, index 00 when no read runs (01 while reading), relative MM:SS:FF = the LBA as a time, absolute = LBA + 150 (LBA 5000: `01 00 01 06 50 01 08 50`); a Setloc alone does not change them. **r4, case `fresh` (the first case after the init steps, so the drive has no position yet; `ack`'s first GetlocP no longer shows the zeros, it follows the fresh read):** GetlocP before any position: eight zeros. A `ReadS` with no Setloc and no SeekP then gives INT3 (stat 22), an INT1 121 ticks later (2 sector periods at 2x) whose sector header reads `00:00:00 mode 0` with all-zero data (its place in the image is `ambiguous`: zeros match anywhere), and **60 ticks after it an INT5 (stat 23, error) with the ready callback called with intr 5** and the read stopped; GetlocP then answers `01 00 00 01 74 00 00 01` (track 1, **index 00**, relative 00:01:74 counting down, absolute 00:00:01: the head is in the pregap just after the disc's start), the same after a Pause. So Redux gives the head a position after such a read (GetlocP stops being zeros: the model agrees on that), but the position is the disc start's pregap and the read errors, where the model reads LBA 0 and goes on; the sequence is not one the probe or the model needs for the game (every measured read here follows a Setloc or a SeekP) | zeros before a position (the relative/absolute fields were as modelled); **r4: a read with no Setloc gives the head a position (`head_valid` was only set by a Setloc/SeekP-consumed position, so GetlocP stayed zero after delivered sectors: fixed in `deliver_sector`; regression `test_read_without_setloc` on a freshly attached image: GetlocP zeros, ReadS with no Setloc, three sectors, GetlocP at LBA 2, Pause, GetlocP; it fails without the fix). Redux's disc-start pregap read and its INT5 are not modelled [A]**; **r2: index 01 whenever there is a position (psx-spx, Subchannel Q index 01 in the data track); Redux's 00 when idle or paused is a kept deviation** |
| Q9 | XA and the data path, [A] 5 | Setmode bit 6 set: audio+real-time sectors raise **no INT1** for the sectors the decoder takes (filter on, matching), the ones it drops (filter on, other file/channel) and with the filter off; data (submode 0) sectors raise INT1. Bit 6 clear (0x80, 0x88, 0xA0, 0xA8): INT1 for **every** sector, audio+real-time included, filter on or off | none: first half **confirmed**; second half **kept against Redux** (psx-spx's order is definite: the data path rejects audio+real-time with the filter on) |
| Q10 | CdMix and the volumes, XA [A] 7 | `CdInit` and `CdReset(1)` store ATV0 = 0x80 (port 1802, idx 2), ATV1 = 0 (1803, idx 2), ATV2 = 0x80 (1801, idx 3), ATV3 = 0 (1802, idx 3), then 0x20 to 1803 idx 3 (apply); `CdReset(0)` stores none. `CdMix(a,b,c,d)` stores a, b, c, d to ATV0..ATV3 in that order, then 0x20; returns in 110 cycles. `CdInit` also resets the callbacks to library defaults, `CdReset(0)` to 0 | yes: field order **confirmed**; the volumes after `CdInit`/`CdReset(1)` are 0x80, 0, 0x80, 0 (not zero: the first XA stream is audible without a `CdMix`) |
| Q11 | busy-poll quantum, [A] 3 | a `CdSync(1)` that finds a command in flight returns 0 after about 330 cycles = 0.09 tick | value recorded; the model's quantum stays 1 tick (the clock's smallest step) |

| Q12 | commands and callbacks from inside a callback (the game's ready callbacks call `Cd_control_retry`: `CdSync(1)` until it says something, then `CdControl(Pause)`), r2 | **Callbacks nest.** `CdControl(Pause)` from a ready callback: Pause's INT3 is handled while the callback runs, the call returns 1 after 0.96 tick (CdControlB: 2.82 ticks, its INT2 and the sync callback nested inside the call, intr 2); `CdSync(1)` there returns 2 when idle. With the ready callback passed by the first, third, ... sector the same holds; Pause's INT2 and the sync callback (intr 2) follow after the outer callback returned (CdControl); no INT1 comes after a Pause; Getstat then shows 02 and a resumed ReadS goes on with the next sector. A sync callback that issues `CdControl`/`CdControlB` (Getstat, Pause) works the same, with the nested sync callbacks run inside the call; GetlocP from a ready callback answers (INT3 with the 8 bytes) | yes: the `dispatching` guard and the loud failure are gone; the model is re-entrant (`pc_cd_advance` and the waits work inside a callback; nesting deeper than `PC_CD_NEST_LIMIT` is the loud failure); tests: `pc_cdtest` `test_callback_commands` |
| Q13 | which responses of a command go through the `result` pointer of `CdControl`, r3 | A buffer filled with a marker (0xEE), the call, a step that ends before the second response is due, then the probe (not the CPU) overwrites the buffer with the marker and a later step waits for the second response: after `Pause` of a read the buffer holds the first response's bytes (`02 00 ...`) when the call returns and **still the marker** after the INT2 (and the sync callback, intr 2, `02 00 ...`, did come); the same for a far `SeekP` (INT3 then, 482 ticks later, INT2). The INT2's bytes reach the sync callback (its `a1`) and `CdSync`'s buffer, never the pointer given to `CdControl`. Not measured: whether `CdControlB`'s last response is written through the pointer (Redux's INT3 and INT2 stat bytes are equal in every case tried, so the probe cannot tell them apart: [A], the model writes the first response only there too). A command whose only response is the INT3 writes it, of course (every `ctl` step's `res`) | yes: `respond` writes `cmd_result` for the first response of the command and clears it; r2's tests passed an automatic buffer that the model wrote through after the callback had returned (a stack use after return, found by review); tests: `pc_cdtest` `lc_read_once` (a marker survives the Pause's INT2, the first response is in the loader's static buffer) and the near-`SeekP` check |
| Q14 | `CdControl`/`CdControlB(ReadN\|ReadS, pos)` with a position and no Setloc of ours (the ring loader's `CdControlB(6, loc)`, `func_8001CF98`), case `readpos`, m7-a110 r2 | **The library sends the Setloc itself.** Commands written to the controller: `02 <MM SS FF>` then `06` (ReadN) or `1B` (ReadS), for `CdControl` and `CdControlB`, at 1x and 2x, 3 positions (LBA 172, 5000, 60000), and with a read already running (the new position wins). Two first responses: INT3 (stat 02, or 22 when a read is running) at 1.0 tick, INT3 (stat 22) at 2.4 ticks, exactly SeekP's pair (Q3: 1.0 and 2.4); the first sector's INT1 120 ticks after the second INT3 at 2x (240 at 1x), the same gap as an explicit Setloc then `ReadS` (INT3 1.0, INT1 121.0); the sync callback and the ready callback are called as for any read. The first sector delivered is the one asked for (header 00:04:22 / 01:08:50 / 13:22:00, located in the image at 172 / 5000 / 60000), the same for ReadN and ReadS; after a Pause GetlocP is at that sector + 1. A **bad position** (`00 60 00`): both commands are still written, both answer INT3 (no INT5: Q7), and the read goes on from the sector after the one last read (173..176 seen), the position ignored. Not measured: Play (3) and SeekL (0x15) with a position (the game never sends them; `param_count()` rejects them) | yes: `has_pos` for ReadN/ReadS as for SeekP (`cd_drive.c`; the first sector is the position's, the Setloc is implied), the pair takes 2 ack times (**[R]** 2.4 measured, the model's 2 as for SeekP, the 0.4 tick being library CPU time); the invalid position stays INT5 with no read, **psx-spx's rule kept against Redux as for Setloc (Q7) [P]**; test `test_read_with_position` |

**Stub audit (r2).** The r1 stub had a load-delay hazard (a register used in the instruction after its `lw`, under `noreorder`), a take buffer that advanced 2060 bytes per `CdGetSector` with no bound (281 takes overran it), and no way for a callback to call the library. All three are fixed (the hazard by loading
the register first; the buffer wraps inside a base and end the plan gives; callbacks have stack frames and call through `cc_run`). Re-running the probe: **no interrupt time changed to the cycle** (INT3 3746, Pause's INT2 7003 later, SeekP's INT2 1,806,341, Init's INT2 4,100,040, the 2-period first sector, the 30-period stall), and so no table value; what grew is the cycle count of a *call that runs a callback inside it* (`CdInit` 4,130,286 → 4,130,642 cycles,
+0.09 tick: the callbacks' own stack frames), which the model never used (it does not model library CPU time).

**What a PASS needs now (r3, extended in r4).** The runner no longer trusts the probe's `PASS` line: the log must end with the `done` marker; every step is in it, with the plan's name, function and arguments; every call has its return; every step has its `idle` line and status-port read count; the planned expectations hold (the command byte among the controller's port writes, a response interrupt, **a second response (INT2) where the case measures one**, INT1, ready and sync callbacks, data takes, callback calls and returns paired); **every response interrupt (INT2, INT3, INT5) of a step that expects one has at least one response byte read through port 1 with its value recovered**; **every callback the library made has its end (`cbend`), last-in first-out, so a nested callback ends before the one it ran in**, in every step; and the always-run `ctrl` steps show the instrumentation itself works (4 index stores, 5 status reads, **3 loads of the response FIFO at index 1**, 4 loads of port 3 for a stub routine that does exactly those; a SeekP with its INT2, the response bytes and its sync callback entered and left; a read with its INT1, ready callback and take; a Pause with its INT2 and sync callback), after installing the callbacks they need themselves (a case that ends in `CdInit`/`CdReset`, like `reset`, drops the library's callbacks). **r5:** every command that sends parameter bytes shows that many parameter writes (their values are the plan's); every callback has its result bytes and every take touched a byte of its buffer; Q9's sector identification (header and location for whole-sector takes, location or a stated `ambiguous` for payload-only ones) and Q12's two sync callbacks are required where the facts rest on them (audit below); and the class is closed by a mechanical **deletion sweep** (`tests/libcd_sweep.py`, "Deletions the plan does not require" below). **r6:** a volume or parameter store counts only with its register index and its byte recovered (`?` is no observation; the value is still never judged), the sweep also blanks every field that can be unrecovered, every Init (and `ack`'s SeekP) shows a sync callback across the command and its wait, `ack`'s reads and Pauses show theirs, `fresh`'s read with no Setloc shows its INT5 and a ready callback called with interrupt 5, and every allow-list row was re-checked against the Q facts (below). **r4:** a SeekP or Init (`CdControl`/`CdControlB`) and the `CdSync(0)` that waits for it are one pair (`mark_pairs`, found by rule, so `seek` and `seekthr` are made of nothing else): the second response (INT2) must be in one of the two steps (a near seek answers at once, a far one in the wait), and every response interrupt in either step has a response byte read through port 1; a seek (`CdControl(SeekP, pos)`) must show the Setloc and SeekP commands and two first responses; every `GetlocP` an 8-byte response; `CdInit`/`CdReset(0|1)` the Getstat, Init and Demute commands, three first responses and Init's second, and for `CdInit`/`CdReset(1)`/`CdMix` the five volume stores; the reads whose facts name a sector (`resume`, `resetstate`, the `ReadS` after a resume in `cbctl`) the INT1, ready callback, a take **located in the image** and the sector header read (`ReadS` of the `fresh` case: no `located`, Redux's zero sectors cannot be placed); the stall reads three INT1 (the gaps are what Q5 measures); `xa` the INT1, ready callback and take for every mode that delivers sectors; the calls from a callback their `CdSync(1)` (`ccsync`); `ack` and `lib` their sync callbacks (and `lib`'s waits their INT2); and **every planned look at memory (`look`: tag, address, length) is in the log whole** (a missing, truncated or misplaced snapshot is a FAIL; the bytes are never judged), which is what Q13's before/after reading of the caller's buffer rests on. The audit below lists, per case, the facts and the observations `validate` requires; the retained 760-step capture of r3 passed all of them (no probe change needed beyond the new `fresh` case), and the reviewer's experiments (all INT2 reads of `seek`/`seekthr`, all response-byte reads of their waits, all `mem` lines of the run) are now FAILs. Only presence and completeness are judged, never a measured value. A selection whose steps need a callback that no earlier step of the selection installed is refused (exit 2, before Redux starts: `plan_problems`; the test runs every single case and `--only reset` with and without the controls' own installs, and the probe was run once with `--only reset`). Anything missing is a FAIL with the raw log kept (`tests/test_redux_libcd.py` has a negative test per rule, with the log text edited: all response-byte reads removed, all INT2 flag reads removed, all `cbend` lines removed, each in the control and in the cases that measure them; r4: one test per audit row removing the observation from the measuring steps with the controls intact, per pair (SeekP and Init, both steps) and per planned look (missing, truncated, misplaced)). The raw log and every other output are checked before Redux starts and opened without following a symbolic link, and a file with more than one hard link is refused (exit 2, nothing written; tests with a symlink and a hard link to an outside sentinel).

**Audit of the measurement cases (r4): the facts each case supplies to this record and the observations `validate` requires of it** (all with the response bytes read for every response interrupt, the return of every call and every callback's end; "controls" = the `ctrl` steps, intact in every selection):

| Case | Facts (Q) | Required observations, per step unless "pair" |
|---|---|---|
| `init`, `reset`, `resetstate` | Q4 sequence and time of `CdInit`/`CdReset(0|1)`, Q10 volumes | commands Getstat, Init, Demute; 3 first responses (INT3) and Init's INT2; for `CdInit`/`CdReset(1)` the 5 volume stores. `resetstate`'s `ReadS` after each: INT1, ready callback, a take located in the image, the header read (Q4 "the read starts at 70000"); its GetlocP: 8 response bytes; its SeekP/wait: pair |
| `fresh` | Q8 zeros before a position; the read with no Setloc | GetlocP: 8 bytes (zeros are a value, not judged); `ReadS`: INT3 **and INT5** (with their bytes), INT1, **two ready callbacks, one of them called with interrupt 5** (Q8 states both), two takes with their headers and the sector identification (`ambiguous` is stated, `none` is not: the all-zero data Q8 reports); Pause: INT2 |
| `ack` | Q1 first-response time of every command, Q2 | command byte, its parameter bytes (count) and an INT3 with its bytes for every step; the sync callback for Getstat, Setmode, Setfilter, Setloc, GetlocP, Pause (inside the call), **`ReadN`/`ReadS` (at their INT3) and both Pauses of a read (at their INT2)** (Q1's "about 0.1 tick later" and Q6's "for every command"); `ReadN`/`ReadS` that had time for a sector (the state "Pause while reading"): INT1 and the ready callback; Pause: INT2; SeekP (2 commands, 2 INT3) and Init with their waits: pair, **and a sync callback across the command and its wait (`pair_cbsync`: Q6's "at the last response", the callback is in either step)** |
| `seek`, `seekthr` | Q3 SeekP's second response against the distance, the 16/17 threshold | every step is half of a pair: SeekP's Setloc and SeekP commands, 2 INT3, INT2 in the command's step or its wait |
| `read` | Q5 implicit seek, first-sector delay | Setloc, ReadS (time for the first sector): INT3, INT1, ready callback; Pause: INT2; SeekP/wait: pair |
| `pause` | Q2 Pause's INT2 in every state | Pause: INT3 and INT2 with bytes (the 20,000-cycle delay is past the INT2); a `ReadS` that was given 20 % more than its first sector's time (`sector_due`: 0xA0 with 700,000 and 1,700,000 cycles, 0x20 with 1,700,000): INT1 and the ready callback, so "reading" means a sector arrived; SeekP/wait: pair |
| `resume` | Q5 which sector comes next, ReadS during a read, SeekP then ReadS | every ReadS/ReadN with time: INT1, ready callback, a take located in the image, the header; Pause: INT2 |
| `stall` | Q5 the 30-period stall, restart | the long reads: 3 INT1 and 3 ready callbacks (the first, the one after the stall, one more); the far read 1 INT1; Pause: INT2; SeekP/wait: pair |
| `setloc` | Q7 bad arguments | the Setloc commands and an INT3 or INT5 with its bytes for each; ReadS/Pause as `read` |
| `getlocp` | Q8 | an 8-byte response for every GetlocP; the `ReadS` before the GetlocPs "while reading": INT1 and the ready callback; SeekP/wait: pair; Pause: INT2 |
| `lib` | Q6 return values, blocking, callbacks | the return of every call; `CdControlB(Getstat/Pause)` and its sync callback; the Getstat issued during a SeekP: its INT2 and 2 sync callbacks; `CdSync(0)` of a busy command: INT2 and a sync callback; `CdControlB(SeekP)`: INT2 and a sync callback in the call |
| `mix` | Q10 field order | the 5 volume stores of each `CdMix` |
| `xa` | Q9 which sectors raise INT1 under which Setmode | every mode that delivers (bit 6 clear, or the data sectors at 2x): INT1, ready callback, a take, and the sector identification: **bit 5 set** (whole-sector takes: 0xE8, 0xE0, 0xA8, 0x28): the header read (`take-hdr`) and the take located in the image (`found` is a place, not `ambiguous`); **bit 5 clear** (payload-only takes: 0x88, 0x80, 0xC8): every take located or stated `ambiguous` (`none` and `outside-ram` are no identification), and with bit 6 clear (0x88, 0x80) at least one located (the data sectors); with bit 6 set (0xC8) Redux's delivered data sectors are all `ambiguous`, accepted explicitly. The two modes at 1x with bit 6 end inside the stall and require only the command's own response; Pause: INT2 |
| `cbctl` | Q12 commands from callbacks | the call made from the callback and its return (`ccall`/`cret` paired), the callbacks as planned (ready; sync with its INT2: **both** sync callbacks where two are there to see: the outer command's and the commanded one's, in the four `SeekP-far-*` steps and in `ReadS-Pause-in-ready-*` / `ReadS-GetlocP-in-ready`, so removing a whole inner pair is a FAIL), the `CdSync(1)` made there (`ccsync`) where the plan makes it, the resumed ReadS: INT1, ready callback, a take located, a header; the look at the callback's buffer |
| `resbuf` | Q13 | Pause and SeekP: INT3, then (the step that outlasts it) INT2 and the sync callback; **every look (the buffer before and after, two markers) present whole** |
| `readpos` | Q14 | ReadN and ReadS (`CdControl`, `CdControlB`, 1x/2x) with a position: the Setloc and the read command among the commands written, two first responses (`commands=[Setloc, cmd]`, `ints=2`), the parameter bytes written, INT1, ready callback and a take located in the image with its header (`TAKEN`) where the plan gives the time, GetlocP's 8 bytes; the bad-position steps show the same two commands and responses, and the read that goes on (INT1, ready callback, takes located in the image, headers) |
| controls | the instrumentation itself | as before: 4 index stores, 5 status reads, 3 FIFO loads, 4 loads of port 3 for `ctl_ports`; a SeekP with INT2, bytes and a paired sync callback; a read with INT1, ready callback, a take; a Pause with INT2 and a sync callback |

**Deletion sweep (r5, extended in r6).** Four review rounds each found one observation that could be deleted from the retained capture while the probe still passed, and the fifth a value that could be *unrecovered*. The sweep tests the whole class: for **every case** and **every kind of observation** the log has, it removes all of that kind from the case's measuring steps (the `ctrl` controls are never touched) and asks `validate` whether the run still passes; it must not, unless the (case, kind, step) is on the list below with a reason. Kinds: commands, parameter bytes, volume stores, the interrupt flag reads of INT1/2/3/5, response-FIFO bytes, interrupt acknowledges, register-index stores and other port accesses, callbacks as **whole pairs** (entry with its `cbend`, last-in first-out; `cbsync`, `cbready`, the callback calls `ccall`/`cret`, the calls `call`/`ret`) and the **last pair** of a step that has exactly two, `ccsync`, takes and their `found` / `touched` / header (`take-hdr`) fields, a callback's result bytes, memory looks, the status-read count and the `idle` line. **r6: field blanking.** The fields of the log that can be unrecovered are blanked too, per case and per step, with the same list: every port line's **byte** and **register index** (`value:<kind>` / `idx:<kind>` for each of command, parameter, volume store, interrupt acknowledge, the INT1/2/3/5 flag reads, response byte, register-index store and the other port accesses: the line stays, its field becomes `?`), a callback's result bytes (`-`) and a take's `found`. The rest of the format has no unrecovered form (a callback's interrupt number, a `mem` byte or address, a take's counts, a header field, a return value, a time): the parser refuses a `?` there as a malformed log (`test_the_log_formats_have_no_unrecovered_form_but_port_values_and_callback_results`), so nothing is left to blank. What `validate` therefore requires: a volume store counts only with its register index **and its byte recovered**, so does a parameter store, a command and a response byte (the values themselves are never judged); the formatters (`brief`, `describe`, plain and raw) print a capture with any of these unrecovered, as `??`, never a traceback (a test blanks every kind on the whole mock log and runs all four). Two modes: per case (all steps of the case at once) and per step (each step on its own; a SeekP/Init and the wait for it are one measurement and lose the kind together). Run on a mock log made from the plan in `tests/test_redux_libcd.py` (both modes, every `pytest`), and by hand on a retained capture: `MML_LIBCD_REAL_LOG=build/pc/libcd/main.log .venv/bin/python -m pytest tests/test_redux_libcd.py -k "real_probe_log or stale"` (the second also fails on a stale row: every alternative of every row, a case, a kind or a step, must cover at least one deletion of the capture that passes). **Result on a fresh 768-step capture (r6): per case 205 deletions that pass and 0 unlisted, per step 4,748 and 0 unlisted, no stale alternative** (r5's kinds alone, on the r5 capture: 87 and 1,804; the added ones are the bookkeeping fields, which the first row lists; before the r6 requirements the volume and parameter bytes of `init`, `mix`, `reset` and `resetstate` were gaps, and the two Init waits' sync callbacks). A deletion that passes is a gap unless listed here, with the table's rows being `ALLOW` in `tests/libcd_sweep.py` (a test compares them); a regex is a full match on the case name and on the step's tag, `\|` is an alternation:

| Cases | Kind | Steps | Why a removal may pass |
|---|---|---|---|
| `.*` | `(?:(?:idx\|value):)?(?:index-store\|port-read-other\|port-write-other)\|value:interrupt-ack` | `.*` | register-index selects and port reads/writes outside the interrupt flag, the response FIFO, the command, the parameters and the volume registers, and the acknowledge's value (its register index is required: it ends the response read): the library's protocol bookkeeping; no fact rests on them and the `ctrl` control checks that the instrumentation sees such accesses |
| `fresh\|getlocp\|pause\|read\|readpos\|reset\|resetstate\|resume\|seek\|seekthr\|setloc\|stall\|xa` | `cbsync-pair` | `.*` | Q6's sync-callback facts (intr 2 for every command that ended well) rest on `ack` and `lib`; here the callback is a by-product of a command whose state or timing is what is measured |
| `cbctl` | `cbsync-pair` | `Setmode-a0\|wait-172\|Setloc-.*\|Getstat-after-.*\|ReadS-resume-.*\|Pause-(CdControl.*\|end)` | Q6's sync-callback facts (intr 2 for every command that ended well) rest on `ack` and `lib`; here the callback is a by-product of a command whose state or timing is what is measured |
| `resbuf` | `cbsync-pair` | `Setmode-a0\|to-172\|Setloc-172\|ReadS` | Q6's sync-callback facts (intr 2 for every command that ended well) rest on `ack` and `lib`; here the callback is a by-product of a command whose state or timing is what is measured |
| `ack\|getlocp\|pause\|read\|resbuf\|stall` | `take\|take-hdr\|found` | `.*` | the sector take is on from the case's set-up; this case's facts are INT times or states, no sector identity is read from the take |
| `cbctl` | `take-hdr\|found` | `ReadS-Pause-in-ready-.*\|ReadS-GetlocP-in-ready` | the ready callback's take in the Pause/GetlocP-from-a-callback steps feeds the callback count (`takes`); Q12's sector-identity facts come from the resumed ReadS of each pair (located, header read) |
| `fresh` | `cbsync-last-pair` | `ReadS-no-Setloc` | Q8 states the INT5 and the ready callback called with interrupt 5 (both required: `int5`, `ready5`); it does not state the sync callback the library also makes for that INT5 |
| `setloc` | `(?:(?:idx\|value):)?int2-flag\|cbsync-last-pair` | `ReadS-after-bad` | a read after a bad SeekP: no fact of Q7 (the Setloc steps' INT3 and stat) rests on whether an earlier command's INT2 or sync callback still comes; it is an outcome, not planned |

**Row-by-row check (r6).** Each row, against the Q facts of its cases ("Measured record" above), asking whether any of them rests on the exempted kind; a row that failed was removed or its requirement added:

| Row | Q facts of those cases | Rests on the exempted kind? |
|---|---|---|
| bookkeeping (all cases): register-index stores, other port accesses, the acknowledge's byte | Q1-Q13 are INT times and flags, response bytes, commands, parameters, volume stores, callbacks and takes, each a required kind (the acknowledge's *register index* is required: it ends the response read) | no: `ctrl` checks the instrumentation sees these accesses |
| sync callback in `fresh getlocp pause read readpos reset resetstate resume seek seekthr setloc stall xa` | `fresh`/`getlocp` Q8 (GetlocP bytes, the read's INT1/INT5 and ready callbacks); `pause` Q2, `read` Q5, `seek`/`seekthr` Q3 (INT times); `reset`/`resetstate` Q4 (the callbacks being *dropped* is an absence, read with the commands and INT3s present, and the ready callback after the reinstall is required: `TAKEN`); `resume`/`stall` Q5; `setloc` Q7 (the INT3 and its stat); `xa` Q9 (INT1) | no: Q1's and Q6's sync-callback facts are measured in `ack` and `lib` (below) |
| `ack`: `wait-SeekP-0`, `SeekP-[12]`, `ReadN`, `ReadS`, `Pause-reading2?`, `wait-Init(-again)?` | Q1 "the sync callback runs about 0.1 tick later" for every command incl. ReadN, ReadS, Pause (reading), SeekP, Init; Q6 "for every command that ended well ... once, at the last response" | **yes: row removed.** `ack` now requires `cbsync` in `ReadN`, `ReadS`, `Pause-reading`, `Pause-reading2`, and `pair_cbsync` across every Init/wait pair and SeekP/wait pair (the callback is in either step; its interrupt number and time stay unjudged) |
| `cbctl`: `Setmode-a0`, `wait-172`, `Setloc-.*`, `Getstat-after-.*`, `ReadS-resume-.*`, `Pause-(CdControl.*\|end)` | Q12: the callbacks of the commands made *from* callbacks (`ReadS-Pause-in-ready-*`, `SeekP-far-*`, `ReadS-GetlocP-in-ready`: `cbsync=2` required in each); the Getstat's stat 02 and the resumed ReadS's next sector (INT3, INT1, takes) | no; **`ReadS-GetlocP-in-ready` removed from the row** (it is a required step since r5, the entry was stale) |
| `resbuf`: `Setmode-a0`, `to-172`, `Setloc-172`, `ReadS` | Q13: the marker before/after in the `Pause-after-second` and `SeekP-after-second` steps, whose sync callbacks (`cbsync=1`) and INT2 are required; their `look`s are required whole | no: the row names the set-up steps |
| take / header / `found` in `ack getlocp pause read resbuf stall` | Q1, Q2, Q3-Q5 times, Q8 bytes, Q13 buffers | no: none names a sector; the take is the case's set-up |
| `cbctl`: `take-hdr`, `found` of `ReadS-Pause-in-ready-*`, `ReadS-GetlocP-in-ready` | Q12's "which sector" facts come from the resumed ReadS of each pair (`TAKEN`: located, header read); these steps' takes are counted (`takes`) | no |
| `fresh`: `found`, `int3-flag`, `int5-flag`, `cbready-last-pair` in `ReadS-no-Setloc` (the old row) | Q8: INT3, the INT1 with a header `00:00:00 mode 0` and all-zero data (`ambiguous`), and 60 ticks later the INT5 with the ready callback called with interrupt 5 | **yes: row removed.** The step now requires INT3 **and** INT5 (`ints=2`, `int5`), both ready callbacks with one called with interrupt 5 (`ready5`), both takes with their headers, and the identification (`ident`: `ambiguous` stated, `none` refused) |
| `fresh`: `cbsync-last-pair` in `ReadS-no-Setloc` (new, narrower) | Q8 states no sync callback for the INT5 | no |
| `setloc`: `int2-flag`, `cbsync-last-pair` in `ReadS-after-bad` | Q7 is the Setloc steps' INT3 and stat 02, with bad BCD digits and bad times accepted; nothing is said of a read after a bad SeekP | no |

Everything not on the list is required by `validate` (in the step it is in, or, for a SeekP/Init and its wait, in one of the two). Counts above the planned minimum are not evidence of anything the probe measures (a resumed read's twelve INT1 and ready callbacks are twelve observations of the one event the plan requires; the periods between them are measured from the log, not judged), which is why only the last pair of a step with exactly two is swept.

Facts that rest on the **absence** of an observation (no INT1 for a decoder-taken sector, no Seek status, no INT1 after a Pause, a `CdReset(0)` storing no volumes) are only as good as the presence required around them: the same step's command, its first response and the Pause that ends the read all have to be in the log, and for the volumes `CdReset(1)` in the same case stores the five.

Not measured, and why: [A] 7 (Setmode bits 0, 1, 2, 4 are not used by the game and stay refused); the model's own guards (`PC_CD_POLL_LIMIT`, `PC_CD_WAIT_LIMIT_TICKS`); XA [A] 1-6 (the decoder's rounding, history and reserved-coding rules: they need the SPU's input and Lua cannot capture it); the second
data-delivery attempt; the threshold of Q3 at other positions; a passive trace of the game's own boot (title, New Game, first stage) was not made: the probe's steps use the same calls the game makes with the same arguments, and `make smoke` is the game-level check, which still
passes. The first draft of Q5 read the 30-period stall as an XA effect; it is the reposition stall (XA reads showed the same gap with the filter on and off, with and without a ready-callback take).

### Test and exit test

`pc_cdtest` (`make pc-test`, no game data): builds a 100-sector synthetic MODE2/2352 image under `build/pc/cdtest-work/` from a formula (sync, BCD header, subheader, a data pattern;
an ISO 9660 PVD at LBA 16, a root directory with `TEST.BIN`, `BIG.BIN` and a sub-directory; Form 1 data sectors; real-time audio sectors of several file/channel values, one data sector in
the middle of them, one audio sector without the real-time bit). Checks (the expected values are derived in the test's comments from the image's construction and the formats, not by running the
code): the SHA-1 vectors of FIPS 180-4 (including the million-`a`); BCD and LBA/MSF (boundaries, round trips, `CdIntToPos`/`CdPosToInt`); the cue parser (good and malformed cues, each error text); the
image reader (every sector, the end, the pregap, a missing BIN, a size that is not a multiple of 2352); the drive through the libcd calls (the response times of each command, callback order and INT
numbers (2 for every completion), the blocking `CdControl` and `CdControlB`, `CdSync` modes and busy polls, Setloc errors, `CdMix` and the volumes after init, each loud failure); read streams in both Setmode sector sizes and both speeds (position, first-sector delay, the reposition stall, period, header and data bytes, the 280-byte
tail, `GetlocP` with its index byte and its zeros before a position, a ReadS with no Setloc on a freshly attached image (GetlocP zeros, three sectors read from LBA 0, GetlocP at LBA 2, still there after the Pause), ReadN; the status byte (Seek from the implicit seek's start to the first sector and from SeekP's first response to its second, Read after; a Getstat in the window; psx-spx's rule, not Redux's); a Pause then ReadS resuming at the last received sector, and a ReadS during a running read keeping its deadlines; SeekP near and far from the head (16 and 17 sectors, both directions); Init's mode 0x20 after CdInit and CdReset(1) (a read with no Setmode shows the header), CdReset(0) running the Init too, leaving the volumes, the position and a pending Setloc (seek, CdReset(0), GetlocP; CdReset(1), CdInit); a Pause during the implicit seek); the XA routing (filter on/off, other files, XA off, Setmode 0x88 with ADPCM off and the filter on, no sink); commands from inside callbacks (`test_callback_commands`: the buffer loader's shape (`Cd_ready_cb_buffer`: the ready callback takes the header and data of each sector, at the last one drops itself, installs the sync callback and runs `CdSync(1)` then `CdControl(Pause)` with the loader's static result buffer), run to its end four times: a Setloc/ReadS of 3 sectors, a second of 2, a third in **the ring loader's order** (`Cd_ready_cb_ring`: Pause first, the sync callback installed after the call, 4 sectors) and a fourth buffer-loader read, so each read starts with what the previous one left (ready callback dropped, sync callback cleared itself); in each the Pause returns 1 once with the read's state in its first response, the sync callback (intr 2) comes after the ready callback returned and not before, a marker left in the result buffer survives the INT2 (Q13), no INT1 follows and a Getstat afterwards sees the motor only; the error path of the same callback (an INT5 passed by hand: the model's reads never fail); a sync callback that itself issues `CdControl` and `CdControlB` (Getstat), with the order begin / nested / return / nested / return / end checked, both nested callbacks passed intr 2, a nesting depth of exactly 2, and a later plain sync callback still arriving once; the nesting limit); a read past the end
and into the pregap; the ISO walk and the HLE read of a 30-sector file against the formula, and a wrong LBA giving other bytes.

`make pc-cd` (`tools/pc/cd_check.py`, `build/pc/pc_cdcheck`; needs `make extract` and `make`; never part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`): for
`disks/us/MML.cue` and, when it exists, `build/us/MML.cue`, the program opens the image read-only, finds `ROCK_NEO.EXE` through the ISO 9660 directory (reads of the PVD and the root
directory go through the HLE, expected LBA 172), reads it with the game's own pattern (Setmode 0xA0, Setloc, ReadS, a ready callback taking the 12-byte header, checking its position and the data into a ring of 10
slots), checks its SHA-1 against `config/disc.us.yaml`, copies the text segment into `ps1ram` at the PS-X EXE header's load address and compares two main data symbols reached through the generated
`syms.ld` (`Cd_file_table`, `D_80087670`, 32 bytes each). The expected bytes are derived at run time by the wrapper (addresses from `build/us/main.elf`, bytes from `extract/us/disc/ROCK_NEO.EXE`),
passed on the command line and never printed or stored; a RAM image that is still zero cannot pass by accident (checked before the copy, and the wrapper refuses an all-zero expectation). Negative runs: a wrong LBA
and a wrong SHA-1 must FAIL, and the program itself reads the right file at LBA + 1 and checks the hash differs, and a read over the end of the image does not succeed. Output stays under `build/pc/cd/`: the log `cdcheck.log` is opened without following a symbolic link, only if it is a plain file with one hard link (so nothing outside `build/` can be truncated through it), and its handle is
used for every run. The generated inputs (`build/pc/syms.ld`, the program) are checked after the build step, so the first run on a fresh `make pc` tree builds them. `pc-cd: PASS (...)` / `FAIL (...)`, exit 0 / 1 (a check failed, a run that times out included) / 2 (setup error: a
missing input, an unusable output path or log, a program that itself exits 2); an absolute `--cue` outside the repository is labelled by its path.

### XA

Part 2 (task `pcxa` r1): the XA-ADPCM decoder, the CdMix volumes as a separate step after it, and an SDL3 player; M6 exit test 4 (an XA file decoded
by the C decoder equals the Python reference, sample for sample; a human listen).

**Sources (legal).** psx-spx only: "CDROM XA Subheader, File, Channel, Interleave" (the coding-info byte), "CDROM XA Audio ADPCM Compression" (the 18 sound
groups of 128 bytes, the header bytes, the data words, `decode_sector`/`decode_28_nibbles`, the pos/neg tables, "Old/Older Values"), "CDROM Sector
Encoding" (the raw layout) and, for the mix, "CDROM Controller" (ATV0..ATV3). `tools/pc/xa_ref.py` was written first from the text alone; `src/pc/cd/xa.c`
is a second reading of the same text, not a port of the Python. No other decoder (emulator, converter, library) was read. Each behaviour is cited in
the code comments.

**The decoder** (`pc_xa_decode_sector(PcXaStream *, raw, out, info)`). A raw sector's 18 groups start at byte 24. A group: bytes 4..11 are the eight unit
headers (bits 0-3 shift, 4-5 filter; 0..3 and 12..15 are copies and are not read), the 28 little-endian data words follow at 0x10. 4-bit: eight units,
nibble k of word j is sample j of unit k; 8-bit: four units, byte k. A sample is `((t << 12 or 8) >> shift) + ((old*f0 + older*f1 + 32) >> 6)`
clamped to s16; shifts 13..15 act as 9; filters pos (0, 60, 115, 98), neg (0, 0, -52, -55). Stereo: the even units are left, the odd ones right, both advance
together; mono: the units in order. A sector gives 4032 samples (4-bit) or 2016 (8-bit) in all, so 4032 or 2016 frames mono and half as many stereo. The
output layout is native (mono one value per frame, stereo L R L R ...); the player and the mix expand mono to two channels.

**The stream state** (`PcXaStream`): the old/older history of each channel (left, right; mono uses the first). It runs from unit to unit and group to group
and sector to sector, and is kept apart per channel. A **change** (file, channel or coding byte differs from the previous decoded sector's) zeroes it [A]; an
**EOF/EOR** sector is decoded like any other and resets nothing [A]; a sector with a **reserved coding byte** is skipped and counted, and the state is left alone [A].

**The mix** (`pc_xa_mix`, applied after decoding, so the exit test sees the raw decoder output). `CdMix` stores four volumes (`pc_cd_get_mix`); left out = (L
* val0 + R * val3) / 0x80, right out = (R * val2 + L * val1) / 0x80, clamped to s16; a mono stream feeds both inputs. **Field order:** psx-spx's registers are
ATV0 = L->L, ATV1 = L->R, ATV2 = R->R, ATV3 = R->L, and `CdlATV`'s `val0..val3` are taken in that register order [A]. The task text listed L->L, L->R, R->L,
R->R; the game's own stereo setting (`val0 = val2 = volume`, `val1 = val3 = 0`, see `src/main/game_80017618.c`) and psx-spx's own example (80h, 0, 80h, 0) only
fit the register order, so that is the one used ([R] confirmed in part 3: the library's `CdMix` stores val0..val3 to ATV0..ATV3 in that order, then applies them, Q10). Before any `CdInit` the stored volumes are zero; [R] `CdInit` and `CdReset(1)` store
0x80, 0, 0x80, 0 (the library's own, measured), so the mixed output is the raw one until the game calls `CdMix`.

**[A] additions of this part** (part 3 could measure only the last item's field order, Q10; the others need the SPU's input, which Redux's Lua API cannot capture, and stay open):

1. The "/64" of the decoder and the "/0x80" of the mix are **floors** (arithmetic shifts); psx-spx gives the "+32" but not what a negative sum does.
2. History at the start of a stream is zero; after a change of (file, channel, coding) it is zeroed again (psx-spx: "usually that from the previous part ... or whatever").
3. EOF/EOR sectors: decoded like any other, no reset. (The inventory below has one EOF sector per stream, `0xE4`, the last of it.)
4. A reserved coding byte (bits 0-1 or 2-3 or 4-5 above 1): the sector is skipped, counted, the state untouched.
5. Coding byte bits 2-3 are one rate field (psx-spx's table writes "2-2" and lists 2-3 as reserved); emphasis (bit 6) is not applied (psx-spx: the formula is unknown).
6. The header copies (group bytes 0..3 and 12..15) are never read.
7. CdlATV field order (above: [R] confirmed by the register stores); mono feeds both CD inputs and saturation is a plain s16 clamp (psx-spx's "incomplete saturation above double volume" is not modelled), still [A]. The former "silent mix before the first `CdMix`" is replaced by [R]'s 0x80, 0, 0x80, 0 after init.

**The inventory** of `XA1812E.XA` (LBA 52,979, 672 sectors of 2336 bytes extracted; counts and values only; `tools/pc/xa_ref.py inventory`): **20 streams**, all file 1,
channels 0..19; **245 audio+real-time sectors** (submode `0x64`, 225 of them, and `0xE4`, 20: the last sector of each stream carries EOF); every audio sector has coding
byte **`0x04`** (mono, 18,900 Hz, 4-bit, no emphasis), so no stream changes format and no sector is reserved; 4032 samples a sector, 987,840 in all; 6 to 20 sectors per stream. The EOF sector is the last of its stream and is the only one whose
subheader copy (bytes 4..7) differs from the first four (20 sectors; the decoder reads the first copy). The other **427 sectors** are Mode 2 with submode `0x00` (426) or `0x80` (1), not audio, which the drive's filter does not deliver to the decoder. No group's header copies differ from
its first bytes, no unused header bit is set (checked on every group), and this file has no 8-bit, no stereo and no 37,800 Hz sector: those paths are exercised by `pc_xatest` and `tests/test_xa_ref.py` only (the rest of the
disc's XA files were not surveyed in this part).

**Tests.** `pc_xatest` (`src/pc/xatest/xatest.c`, `make pc-test`, no game data, one line `pc-xatest: PASS (N checks; ...)`): hand-built sound groups with hand-derived expected values
(derivations in the comments): every filter (a unit with one nonzero input and the decay or growth of the history), shifts 0, 12 and 13..15, both nibble positions, 4- and 8-bit,
mono and stereo, clamping at both ends, the floor, the history across units, groups and sectors and its separation per channel, the header copies not read, identity resets, EOF sectors,
reserved codings; the CdMix matrix (normal, swap, mute, half, double, four different volumes, mono feeding both inputs); and the path through the CD layer on a synthetic image (Setmode 0xC8,
Setfilter per (file, channel), Setloc, ReadS, the sink adapter; filter off with several streams; a reserved sector; EOF sectors; silent before CdMix). `tests/test_xa_ref.py` repeats the unit and
sector cases on the Python reference. A mutation run (a truncating division, shift 13 as 12, one history shared by both channels, swapped nibbles, one filter coefficient off, no reset on a coding change,
a rounding term of 31, swapped stereo, a 512 base for 8-bit, three mix-matrix field swaps) makes `pc_xatest` fail in each case.

**Exit test 4, `make pc-xa`** (`tools/pc/xa_check.py`, `build/pc/pc_xacheck`; needs `make extract` and `make`; never part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`).
For `disks/us/MML.cue` and, when it exists, `build/us/MML.cue`: the wrapper takes the XA file's LBA from `extract/us/disc.xml` and its length from the extracted file, lists the streams with `xa_ref.py`,
and runs `pc_xacheck`, which drives the CD layer like the game (Setmode 0xC8, Setfilter, Setloc, ReadS, the model advanced one tick at a time) for **every** (file, channel) of the file and writes the
decoder's raw PCM per stream under `build/pc/xa/<image>/` (S16LE, native layout, before the mix). The same streams are decoded by `xa_ref.py` straight from the image and compared sample for sample:
per stream `MATCH`, or `DIFF` with the first differing sample index, the two values, the count of differing samples and the lengths. The program's sector, reset and format counts, and its SHA-1 of the
PCM, are checked too (no sector may be reserved or reset, one format per stream). Negative runs: a reference with one filter coefficient changed and one with the history zeroed at every sector must
differ from the C output in every stream. A WAV per stream (`build/pc/xa/<image>/wav/f01c00.wav` ...) is written for the listen. Output stays under `build/` (an outside or symlinked `--out` is exit 2; the log is opened
as `cd_check.py` does; the two decoders also confine their own `--out` when called directly: see below), the image is only read, nothing of the game is stored: the PCM and WAVs are generated files under `build/`. Last line `pc-xa: PASS (...)` / `FAIL (...)`; exit 0 / 1 / 2.
**Output confinement of the decoders called directly.** The decoded samples are game data, so each decoder checks its own destinations, not only the wrapper. `xa_ref.py decode --out X.pcm [--wav X.wav]`: both
names must end in `.pcm` / `.wav`, lie in an existing directory lexically under the repository's `build/` (so a destination spelled through a symlinked `build/`'s target is refused), `build/` itself must not be a symbolic link, and no component below it may be one (the final one included); every
destination is checked before the image is read or anything is opened; the file is then opened `O_NOFOLLOW`, accepted only if it is a plain file with a single hard link, and truncated only after those checks (so the input image, a
link or a hard-linked file elsewhere is never emptied); a violation is exit 2. `pc_xacheck --out DIR` must name an existing directory under `<repository root>/build`, the root being baked into the program at build time (`tools/pc/configure_pc.py` passes `-DPC_REPO_ROOT="<absolute root>"` for this one program), not the current directory: run from anywhere, a foreign tree's `build/` is refused; a relative `DIR` is relative to that root; `build/` and every component below it must be plain directories (no symbolic link), and opens each `f<file>c<channel>.pcm` the same way (a link or a multiply linked file is exit 1, a bad `DIR` exit 2). Tests: `tests/test_xa_ref.py`
(outside paths, a destination, a directory component and a dangling link as symbolic links, a hard link, the suffixes, `build -> .` and `build -> docs` for PCM and WAV) and `tests/test_xa_check.py` (the same on the built `pc_xacheck`, plus a foreign cwd with its own `build/`, and variants of the program built for a scratch root whose `build/` is a link; skipped when it is not built; fixtures that need one filesystem live under `build/pc/`, the rest under pytest's default temp directory).

Result: both images, 20 of 20 streams `MATCH` each (245 sectors, 987,840 samples per image), both negatives differ in 20 of 20.

**Listening** (a human step; nothing in an automated run plays sound). Either open a WAV (`build/pc/xa/disks-us-MML/wav/f01c00.wav`, mono 18,900 Hz, in any player), or play a stream
through the CD layer, the decoder, CdMix and SDL3:

    build/pc/pc_xaplay --listen --cue disks/us/MML.cue --lba 52979 --count 672 --file 1 --channel 0

`pc_xaplay` needs one of `--listen` (the default audio device) and `--dummy` (SDL's dummy audio driver: no sound), so it never plays by accident; `--volume N` (default 0x80) is the CdMix volume,
`--expect-bytes N` checks the number of bytes queued. It opens an `SDL_AudioStream` (S16, 2 channels, the stream's own rate: SDL resamples to the device), sets `CdMix(vol, 0, vol, 0)`, reads with the game's
pattern and moves the model while less than about a quarter of a second of audio is queued, so it plays at the stream's speed. Because it runs at the audio's speed, a long stream takes as long as the audio: there is no total time limit but a **progress watchdog**
(`src/pc/cd/xa_pace.c`): the run fails (exit 1, `stalled while reading/draining: no progress for 10 s`) when for 10 s the drive delivers no sector and the device takes no audio from the queue; the deadline moves on each such step. The final
drain of the queue has its own 10 s limit, refreshed whenever the queue shrinks; a drain that stalls, or a failed `SDL_GetAudioStreamQueued`, is a FAIL (exit 1). `pc_xatest` drives both loops with a simulated clock (a 160 s and a one-hour
stream complete; a dead device, a dead drive, a drain that cannot finish, one that takes 30 s but keeps shrinking, failed queries). `make pc-test` runs it with `--dummy` on the synthetic image only (10 sectors
of 2016 stereo frames = 80,640 bytes). A good decode sounds like clean audio with no clicks at the sector joins, no hiss and no stuttering; what the channels contain was not examined.

**Non-goals of part 2.** The SPU, libsnd and reverb; CDDA; the **hardware's** 37,800/18,900 Hz -> 44,100 Hz resampler (psx-spx: a six-tap zigzag interpolation; SDL's resampler is used instead, a later item: it changes the
sound, not the decoded samples that the exit test compares); sample-accurate timing of the audio against the game's frame clock (the player paces by queue depth, and `pc_xacheck` not at all); and the
emphasis filter.

### Non-goals

CHD input (use `make extract`'s BIN/CUE), CDDA and multi-track images, `CdRead`/`CdReadSync` and the other libcd calls (nothing calls them: the inventory above), a faithful ReadN retry on errors,
the lid and the disc-change state, the real controller's FIFOs and registers (the HLE is at the Psy-Q API, D8), the XA decoder and its player are part 2 (above), the audio mixing with the SPU is not here. The vsync clock that moves the model in the running game is task 10 ("Clock and pad").

## Clock and pad

M6 task 10 (task `pcpad` r1): the virtual vsync clock (the one model time of the PC runtime), the libetc vertical-blank calls, the controller calls of libapi, the pad core, SDL3 keyboard and gamepad
input, and M6 exit test 5. Annotations as in "CD layer": [P] psx-spx, [M] the buffer bytes measured in PCSX-Redux earlier (`.team/m6-design-r2-report.md` §E), [A] a choice where neither settles it
(the list is below; all values of the model are named constants at one place each, so a later Redux probe of the original `VSync`/`VSyncCallback`/pad library replaces a value, not a design).

**Sources (legal).** psx-spx ("Controllers and Memory Cards", "Digital Pad" for the bit table and the answer bytes; "GPU" for the 263 lines of an NTSC frame; the 59.94 Hz of a frame is taken as exactly 60 Hz, 150
ticks), the game's own use of the calls (inventory below), and the buffer bytes measured in Redux (none → `FF FF`, CROSS → byte 3 `BF`, UP → byte 2 `EF`, L1+START → `F7 FB`, SQUARE → byte 3 `7F`; port 1's
buffer is `{00 41 b0 b1}`). No Sony header, library or reference text and no other implementation was read.

### Sources in the tree

| File | What |
|---|---|
| `src/pc/runtime/clock.{h,c}` | the virtual clock: `pc_clock_advance`, the vblank boundaries, the vsync counter, `pc_clock_lines`; in `libpcrt.a` |
| `src/pc/runtime/pad.{h,c}` | the SDL-free pad core: the 16-bit mask, the bytes of the buffers, InitPAD's record, the refresh at each vblank, the optional mask source; in `libpcrt.a` |
| `src/pc/psyq/libetc.c` | `VSync`, `VSyncCallback`, `ResetCallback`, `StopCallback`, `SetVideoMode` over the clock (the signatures of `include/psyq/libetc.h`; `VSync` returns `s32` there since this task: `make check` shows no PS1 byte changed) |
| `src/pc/psyq/libapi.c` | `InitPAD`, `StartPAD`, `StopPAD`, `SendPAD` (a no-op), `ChangeClearPAD` over the pad core |
| `src/pc/cd/cd_drive.{h,c}` | `pc_cd_set_time_hook`: where the drive's own waits spend their time (below) |
| `src/pc/sdl/pad_sdl.{h,c}` | SDL3 keyboard and gamepad into the mask: the one mapping table; its own archive `libpcsdl.a` (needs the SDL3 headers; `libpcrt.a` does not) |
| `src/pc/padtest/padtest.c` | `pc_padtest`, `make pc-test` (no SDL3) |
| `src/pc/padinput/padinput.c` | `pc_padinput`, M6 exit test 5, `make pc-test` (SDL3, dummy video driver, virtual gamepad) |

### What the game uses (the inventory; the scope of the HLE)

Static counts at call sites of the matching build's code (game code, not the library's own text):

* **`VSync`:** 26 sites in main, 3 in LOGO, none in an overlay. Main: `VSync(1)` 23 sites (22 use the return value, 1 does not), `VSync(0)` 2, `VSync(0x48)` 1 (the long wait of the card code). LOGO: `VSync(0)` 3 (return unused).
  `VSync(1)` is a **free-running timer**: `t = VSync(1); work(); elapsed = (VSync(1) - t) & 0xFFFF`, so the call must advance time and return a growing value. No other argument is passed, so a negative mode is a loud failure
  (the library's own card text calls `VSync(-1)` 19 times, in main and in LOGO, as a vblank count for time-outs; it is library text, not game code, and is not run).
* **`VSyncCallback`:** 2 sites in main (one installs `func_800123FC` again after a memory-card pass, one at start-up), 1 in LOGO. The function installed is one line: it adds 1 to a counter (`Frame_vsync_count`
  in main) that the main loop spins on. **The spin is a plain load loop, not a call: it can only end if the loop reaches the clock through an idle hook (`PC_HOOK(idle)`, task 12);** nothing in this layer can make it end.
* **`ResetCallback`:** 2 sites in main (start-up, and after the card pass), 1 in LOGO. **`StopCallback`:** 1 (before the card pass). **`SetVideoMode`:** 1 in main and 1 in LOGO, both `SetVideoMode(0)`.
* **`InitPAD`:** 1 in main, 1 in LOGO, both `InitPAD(buf1, 8, buf2, 8)` (two 8-byte buffers, in main's and LOGO's data). `StartPAD` 1 + 1, `StopPAD` 1 (LOGO), `SendPAD` 1 (LOGO), **`ChangeClearPAD(0)`** 1 + 1.
* **Pad bytes:** the game's reader (`func_800121AC`) takes byte 0, byte 1 >> 4 (the id), the halfword at +2 complemented, and **the word at +4** (copied to a work field): bytes 4 to 7 of the buffer are read, so the HLE fills them (zeros [A]).

### The model

One clock, no threads, no wall clock, no interrupts: **time moves only inside `pc_clock_advance(ticks)`**, and what happens "at a time" happens inside it, in time order, at a safe point (a callback never interrupts game code, it is
called by a call the game made, or by the idle hook).

* **Time unit.** The clock has none of its own: it is `pc_cd_now()` of the CD model (`cd_model.h`: 1 tick = 1/9000 s, one NTSC frame = `PC_CLOCK_VBLANK_TICKS` = 150). Vertical blank number k falls at tick 150·k from the start of the process; a
  span of `ticks` from tick t holds floor((t + ticks)/150) − floor(t/150) vblanks (a boundary at its end is in it, one at its start is not). `pc_clock_reset` makes the next boundary the first multiple of 150 after the CD model's time
  and counts from 0. PAL (180 ticks, 314 lines) is not modelled; `SetVideoMode(1)` is a loud failure.
* **At a boundary, in order:** (1) what the CD model has due up to that tick is delivered first (it is part of moving the model there) [A]; (2) the vsync counter is incremented; (3) the pad refresh; (4) the VSyncCallback function. 2 to 4 are skipped
  (not postponed) while `StopCallback` has the handling off. The callback therefore sees the counter and the pad buffers of its own vblank.
* **One time base.** The CD layer's own blocking calls (`CdInit`, `CdReset`, `CdControl`/`CdControlB`, `CdSync(0)`, and a busy `CdSync(1)` poll) used to call `pc_cd_advance` directly. The CD layer now spends that time through a hook
  (`pc_cd_set_time_hook`, default: `pc_cd_advance` itself, so `pc_cdtest`, `pc_xatest`, `make pc-cd` and `make pc-xa` are unchanged), and `pc_clock_reset` installs `pc_clock_advance` as the hook: a long CD wait has its vblanks in it
  (and their callbacks and pad refreshes), as it has on a console. Moving the CD model by calling `pc_cd_advance` directly crosses boundaries unseen; the clock delivers those vblanks late, one per missed boundary, at its next call.
* **`VSync(mode)`:** `0` advances to the next boundary (a call exactly on one waits a whole frame) and returns [A] the scanlines since the previous wait returned (263 for a frame); `1` takes one tick [A: so a spin on it ends and two
  calls differ] and returns [A] the free-running line counter floor(now·263/150) (32-bit; the game keeps 16 bits of a difference: a frame is 263); `n ≥ 2` waits until n vblanks have passed since the last wait [A] (returns at once if
  they have), and returns like 0. `ResetCallback` restarts that count. With the callbacks stopped, a wait that needs a vblank is a loud failure (it would never end); a poll is fine.
* **`ResetCallback`** turns the handling on and removes the VSyncCallback function (the vsync counter keeps counting: it is the clock's) [A]; it is callable at any time (the game calls it before it installs anything, and LOGO's `VSync(0)` comes first).
* **Re-entrancy.** A callback, CD or vblank, may call the library, and a blocking call moves time through `pc_clock_advance` again. A nested call moves time to its own end and delivers what falls due on the way inside the callback; the outer
  span, when control returns to it, finds the time already there and goes on from where it is (it ends at its own target, or at the nested one's end if that is later). A vblank that falls due while a vblank callback is running is counted and
  refreshes the pad, but its callback does not nest: it runs once more after the current one returns, however many came [A] (a pending interrupt is one bit). Nesting deeper than `PC_CLOCK_NEST_LIMIT` (16) is a loud failure, as the CD layer's own limit.
* **Pacing** (real time) is a frontend concern and not here: the frontend's frame loop would call `pc_clock_advance` by the model time it wants to have passed and sleep or wait for the display; the game's spin on `Frame_vsync_count` gets its
  idle hook there (task 12).

### The pad

`InitPAD(buf0, len0, buf1, len1)` records the two buffers (host pointers: callers pass `MEMMAP_PTR`/`PS1_P` values, C2/D10) and does not write. `StartPAD` starts the refresh and does one at once [A]; `StopPAD` stops it and leaves the buffers as they are [A].
At every vblank while started, port 1 gets `{0x00, 0x41, b0, b1}` then zeros [A beyond the fourth byte] and port 2 `{0xFF, 0, 0, ...}` (no pad: [M] `FF`; the rest [A]); **no write goes past a recorded length** (a buffer shorter than 4 gets the first
bytes of the pattern). The 16-bit mask is the pad core's input (`pc_pad_set_mask` or a source function asked at each refresh), 1 = pressed, bit order of the two data bytes (psx-spx): byte 0 = SELECT, L3, R3, START, UP, RIGHT, DOWN, LEFT;
byte 1 = L2, R2, L1, R1, TRIANGLE, CIRCLE, CROSS, SQUARE; the buffer holds the complement. `ChangeClearPAD(0|1)` is recorded and has no effect [A] (the buffers are refreshed at every vblank, so the game cannot tell); any other value is a loud failure.
`StartPAD` before `InitPAD` is a loud failure. **Digital pad only** (id 0x41): no analog values, no DualShock modes, no rumble, no second player; L3/R3 are in the mask for completeness and a digital pad never sets them (the SDL layer does, from the stick clicks).

**SDL3 input** (`pad_sdl.c`, the one mapping table; an [A] choice, psx-spx has none): keyboard arrows = D-pad, Z X A S = CROSS CIRCLE SQUARE TRIANGLE, Q W = L1 R1, 1 2 = L2 R2, Enter (also keypad) = START, Right Shift = SELECT. Gamepad (SDL's own
mapping): SOUTH/EAST/WEST/NORTH = CROSS/CIRCLE/SQUARE/TRIANGLE, shoulders = L1/R1, BACK/START = SELECT/START, D-pad, stick clicks = L3/R3; a trigger is pressed from 16384 of its 0..32767 axis on (just over half) [A]; the left stick is a second D-pad
from 16384 of ±32768 away from the centre (a dead zone of half) [A]; up to four gamepads, ORed (every gamepad SDL reports is opened; only a test installs an admission filter, `pc_pad_sdl_set_admit_filter`, to keep the machine's real controllers out). The frontend owns the event loop: it passes every `SDL_Event` to `pc_pad_sdl_handle_event` (key events, hot-plug, and focus loss, which releases every key) and the core asks `pc_pad_sdl_mask()` at each vblank.

### Assumptions [A] (all in one place each: `clock.h`, `libetc.c`, `pad.h`, `pad_sdl.h`)

A1 the 150-tick frame and 263 lines (psx-spx's 59.94 Hz taken as 60). A2 delivery order at a boundary: CD events due first, then counter, pad, callback. A3 one deferred callback for vblanks that fall due inside a callback; nesting limit 16.
A4 `VSync(1)` takes 1 tick and returns floor(now·263/150). A5 `VSync(0)`/`VSync(n)` return the lines since the previous wait; `VSync(n)` counts n vblanks from the last wait (or `ResetCallback`). A6 `ResetCallback` removes the callback function, keeps the counter.
A7 `StopCallback` stops counter, pad refresh and callback together. A8 `StartPAD` refreshes at once; `StopPAD` leaves the buffers. A9 bytes 4 and up of port 1 are 0, bytes 1 and up of port 2 are 0. A10 `ChangeClearPAD` is without effect. A11 the SDL mapping, the 50 % trigger
and the stick dead zone. **What a Redux probe of the original library (like `tools/pc/redux_libcd.py`) would settle:** the scanlines `VSync(0)`/`VSync(1)`/`VSync(n)` return and the time `VSync(1)` takes (A4, A5); whether `VSync(n)` counts from the last wait or from the call (A5); what `ResetCallback` and `StopCallback`
leave behind (A6, A7); the order of the vblank work (A2); a vblank inside a callback (A3); the buffer bytes after `StartPAD`, after `StopPAD` and beyond the fourth, port 2's, and what `ChangeClearPAD` changes (A8–A10).

### Test and exit test

`pc_padtest` (`make pc-test`, no SDL3, no game data; a 60-sector synthetic image for the CD waits): mask → bytes for each of the 16 bits and the measured cases (none, CROSS, UP, L1+START, SQUARE) with expected bytes written by hand from the psx-spx table, a
bit-by-bit check of the complement; the buffers (nothing before `StartPAD`, the refresh at `StartPAD`, a mask change showing at the next boundary and not one tick before, `StopPAD`, a second `InitPAD`, every length from 0 to 16 with a guard pattern after
it, port 2, a source overriding the mask, `ChangeClearPAD`, the loud failures); the clock (spans that cross and land on boundaries and the vblank count of each by the definition above, 60 per model second, the line counter, the order counter / pad /
callback with the callback seeing its own pad bytes, `VSyncCallback`/`ResetCallback`/`StopCallback`); `VSync` 0, 1, n and 0x48 (what each returns and how much time it takes, the game's timing idiom over a frame, a spin on `VSync(1)`, the loud failures);
CD waits inside the clock (`CdInit`, `CdControlB`, `CdControl` + `CdSync(0)` and a `CdSync(1)` poll loop all produce exactly the vblanks of their span, callbacks included; without the hook they come late; a read crossing frames: sectors and vblanks in time
order, a sector before the vblank of the same tick; a zero-tick span still delivers what the CD model has due: a Getstat response and a sector on the same tick, which is also a boundary, with a sync callback that issues another `CdControl`: the response, then the sector, then the vblank, then the nested command's response, and the same CD order without the hook; without the fix of `pc_clock_advance` that wait never moves time and a 20 s wall-clock guard turns the hang into a FAIL); re-entrancy (a vblank callback whose `CdInit` crosses seven boundaries, a CD callback whose `CdInit` does, a CD callback that keeps moving the clock: the loud failure). `pc-padtest: PASS (N checks; ...)` / `FAIL (...)`, exit 0 / 1.

**M6 exit test 5, `pc_padinput`** (`make pc-test`; SDL3's dummy video driver, no window ever opens, no game data): SDL key events (`SDL_PushEvent`) and a virtual gamepad (`SDL_AttachVirtualJoystick`, type gamepad, 6 axes and 15 buttons so that button index = `SDL_GamepadButton` and axis index =
`SDL_GamepadAxis`; SDL scales a virtual trigger's raw range onto 0..32767, so the test searches the raw value that gives the trigger value it means) go through `pad_sdl.c` into the pad core; after a clock move to the next vblank port 1's four bytes are compared with the table: every mapped key and
button alone, chords (L1+START `F7 FB`), two keys for one button, an unmapped key, a repeated key-down, focus loss, the trigger one below and at 16384, both triggers, the stick inside the dead zone, at its edge, diagonals, the right stick ignored, keyboard + pad together, release, and the pad unplugged
with a button held, an unrelated pad (everything held on it) plugged in before init and another while running, the multi-pad OR with two admitted pads, and the same devices opened when no filter is set; port 2 stays `FF 00 00 00` throughout. The dummy video driver does not hide the machine's controllers from SDL's joystick layer, so the test installs an admission filter (`pc_pad_sdl_set_admit_filter`, `pad_sdl.h`; hot-plug events pass through it too) that opens only the virtual pads it attaches as its own: a real controller plugged into the machine, held buttons and all, cannot change its result. `pc-padinput: PASS (N checks; ...)` / `FAIL (...)`, exit 0 / 1 / 2 (SDL3 or the virtual gamepad did not start). **A real controller or keyboard is the user's [U] check**, with the interactive mode of the same program (never run by `make`; an automated run never uses it):

```
build/pc/pc_padinput --interactive [--timeout SECONDS]      # default 60; Escape or closing the window ends it; needs a terminal
```

It opens a small window on SDL's real video driver (a keyboard needs a focused window), every gamepad SDL reports (no admission filter, hot-plug included)
and runs the pad core on the virtual clock at one vblank per 16 ms. Port 1's four bytes (`00 41 b2 b3`, 0 = pressed) are printed, with the held buttons, whenever
they change (and drawn in the window); the key map is printed first. It refuses to start unless stdin and stdout are a terminal (exit 2), like `pc_xaplay`
refuses without `--listen`. Checked headless only: the refusal, the argument errors, and a run under a pty on the dummy and on the X11 driver; a key press or a controller is the user's.

### Scripted input

M7 (`m7-start`). The game's front end waits for START at the title, so the PC needs a button press that is not a vblank number and that Redux can make at the same game event.
`pc_game --press MOMENT BUTTON[+BUTTON...][,HOLD]` (repeatable, up to 32; `src/pc/runtime/pad_script.{c,h}`) names the moment like `--dump-at` does (`pass:P` or `cd:N+K`, "Same-moment frames"),
the buttons by name (`SELECT START UP RIGHT DOWN LEFT L1 L2 R1 R2 TRIANGLE CIRCLE CROSS SQUARE`, joined by `+` for a chord) and a hold in **passes of the frame loop** (default 6, 1..1,000,000).
At the loop top that is the moment the mask goes into the pad core (`pc_pad_set_mask`, the path the SDL keyboard feeds; the core hands it to the game at the next vblank, in the wait of that pass);
HOLD tops later it is cleared. Presses may overlap (ORed) and each fires once; one whose moment was passed over never fires. The observer is a second slot in `hooks.c`
(`pc_hooks_set_input_observer`, called before the dump observer at the same top), so presses and dumps share a run. Every change of the mask prints
`pc_game: pad mask 0x.... (press|release) at pass=.. cd=.. since=.. vblank=.. stage=.. window=..`; `--trace-state` prints `pc_game: state at ...` whenever `Game_stage` or the stage window's word
changes (the run to a menu). Each press also prints its own events, `pc_game: press K MOMENT BUTTONS down|up at pass=.. cd=.. since=.. vblank=.. stage=.. window=..` (K = the press's
number in the order of the program's arguments, so a press given after `--` to `game_run.py` is numbered before its own `--press` pairs; `pc_pad_script_events`): the observations the Redux comparison checks, below. MOMENT and BUTTONS are **rendered from the parsed press**, not kept from the text given: the buttons in the order of the list above, each once (`redux_frame.load_presses` normalises the moments file's `button` the same way, so both sides print one text), so no chord is refused for its length (all 14 buttons are 72 characters). `--press` is refused with `--window` (the SDL input owns the mask there).
`game_run.py --press MOMENT BUTTON[,HOLD]` and `--trace-state` pass them on; `make pc-game PRESS="cd:9+400 START" TRACE=1` (one press from `make`; several: `game_run.py` or `--` arguments).

*The frame bound of a scripted run.* The default bound of `game_run.py` is 600 passes, which ends a run long before the title (`cd:9+400` is pass 3819), so a run with presses and no `--frames`
of its own (`FRAMES=N` in `make pc-game`) gets the bound that reaches its latest press: for `pass:P` the pass P + HOLD + 600, for a `cd:N+K` moment, whose pass nobody knows before the run,
6,000 passes (the New Game menu is up at pass 3820, the CROSS of the menu walk is pass 4119; the run takes about 4 s). A run that asks for pictures still has no bound and ends after the last one.
After the run `game_run.py` prints `pc-game: presses: all N went down`, or which never went down; one the frame bound cut off (an explicit `--frames` too small) is `pc-game: FAIL` (exit 1),
one after a stop at a stub only a note.

*Why events, not the smoke's rule.* `redux/boot_smoke.lua` taps START every 120 **vsyncs** from the 30th of its state, until the menu is up: the number of passes between two taps depends on
the clock model (a pass is one to three vblanks), so the same rule on the PC would press at another game moment. A press at `cd:N+K` is the same event on both sides (the anchor of "Same-moment frames"),
and `redux/frame_probe.lua` makes it (`MML_FRAME_PRESS`, from the `press:` list of the moments file: `- {spec: "cd:9+400", button: START, hold: 6}`; the smoke stays at `MML_SMOKE_NO_INPUT=1`, so
nothing but the list presses): the buttons go down at the same loop top and the pad calls (`pad.setOverride`/`clearOverride`) are made at the next `GPU::Vsync`, which is when the PC's core
reads its mask, not from inside the breakpoint. Overlapping presses are the **union** on both sides: the PC ORs the masks, and the probe makes the pad hold the union of the buttons of the
presses that are down (a button one press releases stays down while another still holds it, a release and a press of one button at the same top never let it up), as `tests/test_redux_frame_probe.py`
shows by running the real script under LuaJIT with a mocked pad.
*The shortest hold for the comparison is 4 passes* (`MIN_REDUX_HOLD`, in the moments file's `press:` and in the probe): the smoke's pad use is never shorter than four frames and a pass takes at least one
vsync, so a shorter hold would be a tap the pad was never shown to read (the test applies hold 4 at one top per vsync and finds the pad calls 4 frames apart); `pc_game --press` by hand takes 1.
`redux_frame.py` records the list in `redux.json` (`presses`) and the probe's observations (`press_events`: for each press the loop top, as Redux's pass number, the CD request count and the tops since it,
at which it went down and came up), after checking them (`redux_frame.press_event_problems`, **one function for the log validation and for `frame_run.py` reading a stored reference**): each press down exactly once with its own spec and buttons (an empty observation for a non-empty list, a second down, a release without its down and a press nobody asked for are each a problem), **its counters satisfying the spec** (`cd:N+K` at cd N since K, `pass:P` at pass P),
released once at the down pass + HOLD, and released if the run reached that pass. `frame_run.py` hands the same list to `pc_game`, refuses a reference taken with other input or without
well-formed observations (before the PC runs: exit 2), and compares the PC's `press K ...` lines with the Redux events up to the last moment both sides reached: a `cd:` press by `(cd, since)` (the pass numbers differ by the constant 2 of
"Same-moment frames"), a `pass:` press by its pass; a fire missing, shifted, early or double on the PC is `DIFF input: ...` and an unexpected result. Tests: `pc_padtest` (`test_pad_script`: the grammar, hand-counted
press and release tops, overlap, the event list, a passed-over moment, the observer order, the mask into port 1's buffer), `tests/test_pc_frame.py`, `tests/test_redux_frame_probe.py`.

### Non-goals

PAL, analog pads and DualShock modes, rumble, a second pad, the memory-card library (its own `VSync(-1)` time-outs), the real pad protocol and its timing (the HLE is at the Psy-Q API, D8), pacing to real time, the idle hook that ends the main loop's spin on `Frame_vsync_count` (task 12), and a Redux probe
of the original library (the list in "Assumptions" says what it would settle).

## Kernel and events

M7 task `m7-coro`: the BIOS kernel calls the boot rung makes, as far as they are real (threads, events, critical sections), and the coroutine layer under the threads. Sources: the M7 design study (`.team/m7-design-r1-report.md`, A and B: counts and values measured once
in PCSX-Redux; no Redux log is read by the test), the game's own asm for the kernel block (the two functions that read the kernel area), psx-spx for the handle forms. Values neither settles are marked [A]. Not modelled here, by design: the memory-card events' timing (a completion
is a function of the clock, `DeliverEvent` from `pc_clock_advance`; it needs the card HLE and its own Redux measurement, study B.3), the exception event's callback (the PC has no CPU exceptions: it never runs), `FlushCache` (a no-op: "libgte set-up and libsys"), libspu's internal event traffic
(it vanishes when libspu is stubbed at its API).

### Sources in the tree

| File | What |
|---|---|
| `src/pc/runtime/coro.{h,c}` | `pc_coro_new/switch/destroy/release_all/current/main`; one ucontext section is the only backend-specific code (a Windows fiber backend replaces that section, not the API); in `libpcrt.a` |
| `src/pc/runtime/kernel.h` | the kernel block's types (`PcPcb`, `PcTcb`, `PS1_LAYOUT`), the constants, `pc_kernel_init`, the accessors the tests use |
| `src/pc/psyq/libkernel.c` | `OpenTh`, `ChangeTh`, `CloseTh`, `EnterCriticalSection`, `ExitCriticalSection`, `OpenEvent`, `EnableEvent`, `DisableEvent`, `CloseEvent`, `TestEvent`, `DeliverEvent` and `pc_kernel_init` (prototypes in `include/psyq/libapi.h`, written from the game's use and psx-spx, no Sony header; `OpenEvent`, `EnableEvent`, `ChangeTh` and the critical sections have exactly the types the `decomp` branch's header gives them, so the merge is a textual conflict only) |
| `include/memmap.h` | `PS1_KVAR_PCB` (0x108), `PS1_KVAR_TCB` (0x110): offsets into `ps1ram` (KUSEG), and `PS1_KERNEL_BLOCK`; `include/psyq/libapi.h` also has `TH_HANDLE(n)`, the thread handle encoding |
| `src/pc/threadtest/threadtest.c` | `pc_threadtest`, `make pc-test` and `make pc-san-test` |

### Threads: coroutines

The game's threads are a cooperative scheduler: one scheduler thread (the program's main thread, handle `0xFF000000`) and at most two more contexts (`0xFF000001` the task slot, `0xFF000002` the CD helper); a task runs until it calls `ChangeTh(main)`, there is no switch between two tasks and none
from library code, `ChangeTh` returns 1 on both sides (measured: 282 calls at boot, 618 up to the menu). One round trip per game frame. So any coroutine mechanism does, and the choice is about sanitizers and portability, not speed (ucontext 318 ns per switch, 614 ns with the ASan annotations, at about
300 switches per second of game time). D-M7: ucontext behind `pc_coro`.

- `OpenTh(entry, sp, gp)` makes a suspended coroutine (256 KiB `mmap` stack, a guard page below it) and returns the lowest free handle `0xFF000001..3`; the PS1 `sp` and `gp` are recorded in the TCB (+0x7C, +0x78) and never used. A restart (`CloseTh` then `OpenTh` on the same slot) gets the same handle
  again [A: the lowest free slot; the real kernel's table is small, 4 here]. A fifth thread (a fourth task) is a loud failure. Handles are `TH_HANDLE(n)`. `OpenTh` changes only the fields it owns (status, gp, sp) and `CloseTh` only the status: SR, which the scheduler writes before it opens any thread, stays across opens, switches, closes and reopens.
- `ChangeTh(h)` switches to `h`, returns 1 when this thread is resumed ([M] on the BIOS Redux loaded, probably SCPH-7001, both sides); to the running thread it does nothing. The first run of a thread starts its entry from the top; an entry that returns is a loud failure.
- `CloseTh(h)` frees a thread and returns 1; the main thread cannot be closed. A thread suspended mid-function is destroyed without unwinding (the restart pattern abandons one that way: the game's `func_80012F78` yields and never comes back), its stack just freed.
  **A thread may close itself** (`func_80012ECC`: slot state 0, `EnterCriticalSection`, `CloseTh` on its own handle, `ExitCriticalSection`, `ChangeTh` to the main thread; the fade task and the stage-load task end this way). Facts: [psx-spx] ("BIOS Thread Functions") `CloseTh` marks the TCB free and nothing more, and returns 1, also for a handle that is already closed; [M] on **the BIOS Redux loaded** (probably the retail SCPH-7001, not recorded: "Which BIOS Redux runs" in `docs/emulator.md`; a passive probe in the boot smoke, scratch only, on the game's own calls: 6 self-closes of thread 2 between frames 1921 and 2787) `CloseTh` on the running thread returns 1, the TCB's status word is 0x1000 (free) at once, and word 0 of the PCB (the running thread's TCB) still names the closed TCB until the `ChangeTh`, which is the next kernel call; the closed slot is not reopened between the two. The status word of a not-running thread's TCB is free right after `CloseTh` as well ([psx-spx]: the TCB is marked free), and the return value 1 there is [psx-spx] too (only the self-close return was measured, on Redux's BIOS). The sequence the game uses, self-close then `ChangeTh` away, is supported. [A] (not observed, conservative): an `OpenTh` between the self-close and the `ChangeTh` would pick the closed running thread's TCB (lowest free), and on the real kernel the `ChangeTh` then saves the old context over the thread just opened: undefined, so `OpenTh` stops loudly there (`would be reopened`); that reopen-before-switch is deliberately rejected. Two more loud stops are not evidence gaps: [psx-spx] `ChangeTh` on an unused or invalid handle crashes the real kernel (the stop is the HLE reporting a documented failure), and a repeated `CloseTh` on a handle already closed is, per psx-spx, a harmless call that returns 1; the HLE's abort there (`not an open thread`) is an **explicit HLE restriction**, stricter than the BIOS contract, because no game path closes a closed thread and one would be a bug in the port. On the PC the slot is free at once the same way (status 0x1000, `threads[]` entry cleared, `pc_kernel_current_thread()` and the PCB word keep the closed thread until the switch), but the coroutine keeps running: its stack cannot be freed under it. `pc_coro_destroy` on the running coroutine only marks it (`doomed`); the next `pc_coro_switch` away from it never returns, and the coroutine switched to frees it, right after its own swap returns or, for a thread's first run, at the start of the trampoline (`reap`). Under ASan the doomed switch is the terminal one (`__sanitizer_start_switch_fiber(NULL, ...)`, which frees the fake stack), so no `san_retire` is needed. A doomed coroutine cannot be switched to or destroyed again; the `atexit` walk still sees it until it is freed. After the switch the slot is free for `OpenTh` again and gets the same handle (a restart).
- Stack: 256 KiB (the PS1's were 1-4 KiB; native and sanitizer frames are several times larger). The guard page makes an overrun a SIGSEGV instead of a silent write into the next mapping.
- **ASan.** The switches carry `__sanitizer_start_switch_fiber`/`finish_switch_fiber` (the first entry passes no fake stack; the main coroutine's bounds are learnt at its first switch away), the stack is `__asan_unpoison_memory_region`'d when handed out and when freed, an `atexit` walk (`pc_coro_release_all`) frees a coroutine the game never closed (so a leak report
  means something; the one running when `exit` is called stays). **Fake stacks.** With `detect_stack_use_after_return=1` (`make pc-san-test` sets it) ASan gives each stack that ran a function with address-taken locals a separate fake stack (about 2.8 MiB); only a fiber leaving definitely, `__sanitizer_start_switch_fiber(NULL, ...)`, frees it. An abandoned
  coroutine cannot make that call and must not be resumed (its game frames would run), so the survivor does the protocol for it (`san_retire`): a start/finish pair into the doomed coroutine's sanitizer context (its saved fake stack and bounds), the terminal start with NULL, and the finish back, all on the survivor's own stack; then the ordinary stack is unmapped.
  `CloseTh`/`pc_coro_destroy` and the `atexit` walk both go through it. Without it, 400 restarts left 400 fake stacks mapped (review r1). ASan prints one line, `ASan doesn't fully support makecontext/swapcontext...`, at start-up of every sanitized program that creates a coroutine; `san_test.py`'s report pattern does not match it, and it is not a finding. Measured: ASan's own `swapcontext`
  interceptor already clears the shadow of the stack it switches to, so the abandon-and-reuse case is silent with or without our unpoison call (the call stays for a backend without that interceptor); the same interceptor means poison of a *suspended* coroutine's frames does not survive a switch: an overrun is caught
  while a coroutine runs, not by a stale redzone. UBSan has no interaction.

### Critical sections

No-ops with a signed nesting counter (`pc_kernel_critical_depth()`; 0 when balanced). The PC has no asynchronous interrupts: `src/pc/runtime/clock.c` calls the vblank and CD callbacks only inside `pc_clock_advance`, so game code is never preempted and a section is atomic by construction. The counter is for
the tests; an `ExitCriticalSection` without an `Enter` makes it negative and is not a failure (a switch can sit between the two halves; the net balances). `EnterCriticalSection` returns 1 for the outermost section, 0 for a nested one [A: the real call reports whether interrupts were on; the game ignores it].

### Events

A table of `PC_KERNEL_EVENTS` (32) [A: the game keeps at most 9 open] entries, no timing. Each entry is in one of psx-spx's EvCB states ("BIOS Event Functions", "Control Blocks"): **disabled** (0x1000: just opened, or after `DisableEvent`), **busy** (0x2000: enabled, waiting) or **ready** (0x4000: a delivery happened, `TestEvent` has not taken it).
`OpenEvent(class, spec, mode, func)` returns `0xF1000000 + lowest free index` (disabled); `EnableEvent` makes the event busy (a delivery that was ready is forgotten), `DisableEvent` makes it disabled, `CloseEvent` frees it, all return 1; `TestEvent` returns 1 and makes a *ready* event busy again, 0 for every other state (a disabled event reports nothing); a handle that is not open is
a loud failure. `DeliverEvent(class, spec)` reaches every *busy* event of that class and spec: in callback mode (`0x1000`) the function is called if there is one and the event stays busy (a callback event is never ready; with a NULL function nothing happens); in flag mode (`0x2000`) it becomes ready; another mode value does nothing [A]. A disabled or ready event is left as it is. [A: the game does not exercise delivery before the memory-card screens.] With libspu and the memory card stubbed nothing
delivers, so every `TestEvent` returns 0 and the exception callback never runs: exactly what the boot rung needs. Later the memory-card HLE calls `DeliverEvent` from the clock; the class/spec/tick values are measured by `redux_libcard.py` ("Memory card", "Measured record").

### The kernel block

Two game functions read the BIOS kernel area (the only two `($zero)`-based accesses in the EXE): the slot set-up (`func_80012BC4`) loads the word at KUSEG 0x110, reads the gp word of TCB 0 (+0x78) and writes the status word `0x40000404` at `base + 0xC0 * k + 0x94` for k = 1..4 (a loop counter that starts at 0 but an offset that starts at 0xC0: the main thread's SR is not written, and the fourth write lands one TCB *past* a 4-entry table; the loop does not tell the table size, the disc's `SYSTEM.CNF` names 4 TCBs); the exception callback
(`func_8001246C`) loads the word at 0x108, then word 0 of what that points to, and copies the 0xC0 bytes of that TCB (+0x88 and +0x98 are read). So: **0x108 holds the address of the process control block, whose word 0 is the running thread's TCB; 0x110 holds the address of the TCB table** (the study's
text said "0x110 follows the current thread": the asm shows it is the table base and stays put; the current thread is the PCB's word 0). On the PC both are words of `ps1ram` pointing into a block at `PS1_KERNEL_BLOCK` (0x80000800: inside the kernel area the Redux comparison masks, away from the BIOS vectors): a 0x10-byte
`PcPcb`, then 4 `PcTcb` of 0xC0 bytes and one reserved TCB-sized slot (`PC_KERNEL_BLOCK_SIZE`; the game's fourth SR write lands in it and nothing reads it back; `PS1_LAYOUT`; the offsets the game uses are asserted at compile time, the other field names are psx-spx's order and unread). `pc_kernel_init()` builds it (zero, the words, TCB 0 in use and current, the others free); the entry point calls it once before any game code,
nothing calls it from a constructor. `ChangeTh` writes the PCB's word 0. The TCBs' registers are not saved (the coroutine holds the context); only status, gp, sp and what the game writes there are meaningful, and the HLE keeps what the game wrote (SR above all: psx-spx has `OpenTh` leave SR alone and `CloseTh` only mark the TCB free). Free/in-use status words `0x1000`/`0x4000` are [A] (psx-spx).

### Measured record (kernel-call probe)

`tools/pc/redux_kernel.py` (`docs/emulator.md`, "Kernel-call probe"; M7 task 3) ran the boot smoke in PCSX-Redux (BIOS not recorded, probably SCPH-7001) with Exec breakpoints on the 56 kernel-call wrappers and library functions main uses (247 return sites; two runs, 9,069 calls each, identical). Thread calls per smoke state, `OpenTh / CloseTh / ChangeTh (to a task + back to the scheduler) / EnterCriticalSection`: LOGO 3 / 2 / 282 (141 + 141) / 15 (5 from game code, 10 from the library); MENU 5 / 4 / 618 (309 + 309) / 8; STAGE 2 / 2 / 92 (46 + 46) / 3; LIVE 1 / 2 / 594 (297 + 297) / 3. These are the study's A.1 numbers exactly (the study's "1 + 14" Enter split in LOGO differs only by where the line between game and library code is drawn). `ChangeTh` by return address: `0x80012d4c` x793 (scheduler to a task), `0x80012ebc` x783, `0x80012f10` x6, `0x80012f94` x4 (a task to the scheduler). The `OpenTh` handles are `0xFF000001` (tasks, entries `0x800131fc`, `0x80013420`, `0x800155a4`, stack `0x801fec00`) and `0xFF000002` (the CD helper, entry `0x80017e94`, stack `0x801ff400`). `ReturnFromException` is entered 2,198 / 3 / 1,739 / 87 / 1,581 times (LOGO / TITLE / MENU / STAGE / LIVE) and never returns to the caller; 9 calls never returned because their thread was restarted (the slot's next `OpenTh` cleared them), 2 `ChangeTh` calls were pending when the run ended.

**InitGeom, cold start (retires the [A] of DQB, ZSF3, ZSF4).** Passive: the registers at the call already held LOGO's values (OFX `0x01400000`, OFY `0x00F00000`, H `0x400`, DQA `0xFFFFF9E9`, DQB `0x01400000`, ZSF3 `0x155`, ZSF4 `0x100`); after it OFX 0, OFY 0, H `0x3E8`, DQA `0xFFFFEF9E`, the other three unchanged, SR `0x40020401` before and after. Active (`--poison-geom`: control registers 24..30 set to `0x5A5A0000 + i` at the entry): the call overwrote all seven with the HLE's values, DQB `0x01400000`, ZSF3 `0x155` and ZSF4 `0x100` included, and no other control register changed (poisoned run of the final tool: exit 0, `validate_log()` clean, 9069 calls, `main control` present; its calls, rungs, frames, `__main` counts and A.1 table equal the passive run's, only the poison fields and the extra `geom-natural` capture differ). **Verdict MATCH**: `libgte.c`'s `InitGeom` writes exactly what the original does; the three registers are measured, not assumed. (No change to `libgte.c`'s code; its comments now say [M].)

**`__main` (retires the [A] "no static constructors").** Between its entry and its return the original executes 2 instructions at 2 distinct pcs (`0x80067ff8`, `0x80067ffc`), enters no function and stores nothing to RAM (0 stores; 0 of 512 pages differ); a control window (from the return to the next kernel call) shows 1 store and 1 changed page, so the measurement can see a change. Static evidence agrees: `main.elf` has the sections `.main` and `.shl_slot` only, no ctor/dtor/init_array symbol, `main.map` and `main.ld` do not mention one, and crt0 (`__SN_ENTRY_POINT`, `0x80068000`) clears bss, calls `InitHeap` and then main's start function with no constructor loop. **The PC needs no constructor list.**

### Test

`pc_threadtest` (`make pc-test`, `make pc-san-test`; no SDL3, no game data; the facts are hand-coded from the study, no Redux log needed; it links `libgame.a` and `syms.ld` under `--gc-sections` (the game objects are built with `-ffunction-sections`, so only what the test names is kept) and runs the FUNCTIONAL `func_80012BC4` itself after `pc_kernel_init()`: the four slots, SR in TCBs 1..4, the nine routine words, the running-slot word; the kernel variables are read through their KSEG0 alias, `ps1_to_host` aborts on the KUSEG address, which the test would catch): 1,000 scheduler/task round trips with an order counter and the return value 1 on both sides; the restart pattern (600 restarts through two entries, each starting from the top, a yield resuming where it
stopped, the same handle every time, nothing running after the abandon; frames that write a big local array on the reused stack); three live contexts (handles `TH_HANDLE(n)` against the written-out `0xFF000001/2/3`, the fixed interleaving `A0B0A1B1A2B2`, the PCB word and the table base seen from inside each thread, the SR word `0x40000404` written the way `func_80012BC4` does **before** the threads are opened (k = 1..4, the fourth into the reserved slot) and still there after the opens, the switches, a close and a reopen; gp and sp recorded);
the table limits and every loud failure (bad handle, closing the main thread, a fourth task); a thread closing itself (the game's own `func_80012ECC` and a hand-written twin: `CloseTh` returns 1, the TCB free and the PCB word unchanged seen from inside, `ExitCriticalSection` working after the close, the switch to main or to a thread not yet started, the slot reopened with the same handle, `OpenTh` between close and switch loud, 340 + 320 cycles with the mapped address space bounded; both resource checks fail with `reap` not freeing); the event table (the memory card's 8 events and the exception event with their handles, nothing delivered → 0, deliver → 1 then 0, ready → disable → test is 0, ready → enable → test is 0, disabled and closed events not delivered, handle reuse, the callback mode never ready, a callback event with a NULL function staying busy, the full table);
resources across repeated abandonment (320 restarts of a thread suspended with a live address-taken local, and 40 coroutines parked then given back by `pc_coro_release_all`: the address space in `/proc/self/maps` must not grow by more than 4 MiB; under ASan with `detect_stack_use_after_return=1` the unfixed code grew it by 2.8 MiB per restart, and both checks fail with `san_retire` disabled);
critical-section balance (also across a switch); a 128 KiB local on the default stack; the guard page in a child process (the byte just below the stack kills the child with SIGSEGV, the lowest usable byte does not; an entry that returns aborts; each child has a 20 s deadline, a hanging one is killed and reaped, `EINTR` retried, and a control child that hangs proves the watchdog); a thread left suspended at exit (no leak under LeakSanitizer). `pc-threadtest: PASS (N checks; ...)`.
`pc_santest coro-overrun` (the twelfth negative control) overruns a local inside a coroutine and must be reported by ASan with the coroutine's own frame; the `none` control also runs a clean coroutine.

### What R4 still owes

`OpenTh` and `OpenEvent` take native function pointers. A thread entry or an event callback that asm-era code reads from a ps1ram word (`OpenEvent(0xF0000010, 0x1000, 0x1000, 0x8001246C)` is a literal address in asm today) is a `u32` and goes through `PS1_FN` at that call site, which needs the address-to-function table
(`pc_ps1_fn`, "Callbacks and resident targets"); the table now exists ("R4 table", generated by `tools/pc/closure.py`); there is one `/* R4 */` comment at each of the two places, to be resolved with `PS1_FN` when `pc_game` runs the threads. Also not done: the Redux probe of the kernel calls (`FlushCache` and the memory-card set-up calls are no-ops now: "libgte set-up and libsys").

## Memory card

M7 task 19, part 1 (`.team/m7-design-r1-report.md` B.2/B.3, C.2, task 19, R-B1): what the game calls, and what the original does when it is called, measured in PCSX-Redux. **No HLE yet**: `InitCARD`, `StartCARD` and `_bu_init` stay the no-ops of "libgte set-up and libsys", the other card calls have no HLE and (when the stage path reaches them) are `pc_missing_lib` stubs. Part 2 (the HLE) rests on this section. Facts only: names, addresses, values, counts; no library code was read, the data written to a card is a formula of ours.

**What was measured is the BIOS Redux loaded** (not recorded by the probe; probably the retail SCPH-7001, so a Sony BIOS, not OpenBIOS as this section first said; `docs/emulator.md`, "Which BIOS Redux runs"). `_card_info`, `_card_load`, `_card_write`, `_new_card`, `_bu_init` and the BIOS file calls are not library code in the EXE: each is an 8-byte wrapper (`li t2,0xA0|0xB0; jr t2; li t1,N`) into the BIOS (A-calls `0x70` `_bu_init`, `0xAB` `_card_info`, `0xAC` `_card_load`; B-calls `0x4E` `_card_write`, `0x50` `_new_card`, `0x4A`-`0x4C` `InitCARD2`/`StartCARD2`/`StopCARD2`, `0x32`-`0x36` `open`/`read`/`write`/`close`, `0x41` `format`, `0x42`/`0x43` `firstfile`/`nextfile`, `0x07`/`0x08`/`0x0A`/`0x0B`/`0x0C` the event calls). So **returns, event classes/specs and their order are the contract the game was written against only as far as that BIOS follows psx-spx; the durations are its own** (2 vblanks per 128-byte sector, a 71-72-vblank `_card_load`; whether another BIOS revision or a console is faster is not measured). The HLE therefore models classes, specs, order and returns, and treats durations as parameters bounded by what the game's own waits tolerate (below).

### Survey (no Redux; `build/us/main.elf` and the overlay ELFs)

| name | wrapper | game call sites (all in main; no overlay calls any) | return used by the game |
|---|---|---|---|
| `InitCARD(1)` / `StartCARD` / `_bu_init` | `0x8007FC88`→`InitCARD2` `0x8007FD40`, `0x8007FCE0`→`StartCARD2` `0x8007FD50`, `0x8007FC00` | `func_8006479C` (boot, C) only | no |
| `StopCARD` / `_ExitCard` | `0x8007FD18` / `0x8007FD70` | none | - |
| `_card_info(chan)` | `0x8007FC10` | `func_80064A7C`, `func_80064B60`, `func_80064BB4` | yes |
| `_card_load(chan)` | `0x8007FC20` | `func_80064A7C` | yes |
| `_card_clear(chan)` | `0x8007FC50` (56 bytes: `_new_card`, then `_card_write(chan, 63, 0)`) | `func_80064A7C` | yes |
| `_card_write(chan, sector, buf)`, `_new_card` | `0x8007FC30`, `0x8007FC40` | `func_80064FF0` (and inside `_card_clear`) | yes |
| `open` ×4, `write`, `read`, `close` ×3 | `0x8007FF90`, `0x8007FFB0`, `0x8007FFA0`, `0x8007FFC0` | `func_80064D74` (3 open, write, 2 close), `func_80064EA4` (open, read, close) | yes |
| `format`, `firstfile`, `nextfile` | `0x8007FFD0`, `0x8007FFE0`, `0x8007FFF0` | `func_80064F8C`, `func_80064C08` (both) | yes |
| `OpenEvent` ×8, `EnableEvent` ×8 | `0x8007FED0`, `0x8007FF00` | `func_8006479C` (+1 each in `func_80012938`, the exception event) | handles kept |
| `TestEvent` | `0x8007FEF0` | 16 sites in `func_8006491C`, `func_80064984`, `func_800649EC`, `func_80064A34` (+2 in libspu's `SpuIsTransferCompleted`) | yes (the polling loops) |
| `DeliverEvent` | `0x8007FEC0` | library only | - |

`lseek`, `erase`, `delete`, `rename`, `_card_read` and `_card_status`/`_card_wait` are not in the EXE. The card layer is `func_8006479C` (C, 384 bytes, FUNCTIONAL/MATCHING) and, all still asm, `func_8006491C` 104, `func_80064984` 104, `func_800649EC` 72, `func_80064A34` 72, `func_80064A7C` 228, `func_80064B60` 84, `func_80064BB4` 84, `func_80064C08` 176, `func_80064CB8` 188, `func_80064D74` 304, `func_80064EA4` 232, `func_80064F8C` 100, `func_80064FF0` 116, `func_80065064` 800 bytes (14 functions, 2,664 bytes, plus the dispatcher `func_80064060`, C). The card screens are the state machine `func_800665FC` (asm, dispatching through the 11-entry table at `0x8008FD10`, state byte `0x800A8914`), reached from `func_800164B4` (C, game state 6), `func_80013CA0` (asm) and the SUPPORT overlay's `func_801DB8F8`. In the boot-to-first-stage coverage run only `func_8006479C` and `func_80064060` are entered, so **no card function is on the stage path**.

### The tool

`tools/pc/redux_libcard.py` (+ `redux/libcard_probe.lua`, `tools/pc/redux/libcard_stub.{S,ld}`; `docs/emulator.md`, "libcard probe"; tests `tests/test_redux_libcard.py`; no `make` target; not part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`). It follows `redux_libcd.py`: the built `ROCK_NEO.EXE` is booted headless (`-no-ui -interpreter -softgpu`, `nice -n 10`, own process group, timeout), a stub of ours (assembled under `build/`) is put at `0x801E0000` at the EXE's `main`, and calls one function per step: `ResetCallback`, `InitPAD`/`StartPAD` (the game starts the pad before the card), the 8 `OpenEvent`/`EnableEvent` of `func_8006479C`, then the card calls and the file calls of the plan, each case followed by waits that poll the 8 events with `TestEvent` the way the game's polling functions do. **How an event is observed:** a delivery happens inside the BIOS and, for the hardware class, never passes the B-call vector, and polling alone only gives the granularity of the poll loop. So the probe sets a Write breakpoint on the status word of each of the 8 control blocks in the kernel's event table (table base and size from the words at `0x120`/`0x124`; one store of `0x4000` = a delivery, one of `0x2000` = a `TestEvent` that took it or an `UnDeliverEvent`), checks the control blocks' class, spec, mode and status right after the opens (so the table is where the probe looks), and has the stub's own `TestEvent` polls as the second observer; an Exec breakpoint on the B vector logs the `DeliverEvent`/`UnDeliverEvent` (calls 7 and 0x20) that pass it. Times are CPU-cycle counts from the call, printed in model ticks (1/9000 s, the CD layer's unit; one vblank = 150 ticks, counted from the real `GPU::Vsync` lines). The SIO port's accesses (data register in and out, control register out) are counts. Card files are Redux's own, fresh per run under `build/pc/libcard-work/<tmp>` (`-memcard1/-memcard2`, empty); the run's working directory is that scratch directory, so the user's `bin/pcsx-redux/pcsx.json` and memory cards are never read or written.

Options: `--variant present` (default; both slots hold a card) `swapped` (the same plan, slot 2 first) `nocard` (slot 2 empty) `infoq` (when `_card_info` refuses) `loadq` (what `_card_load`'s duration depends on); `--only CASE` (`init` and `idle` always run); `--out DIR` (default `build/pc/libcard`, raw logs `<variant>.log`, kept for a failed run too); `--cue`, `--redux`, `--timeout`, `--cycles`, `--full`, `--list`; `--revalidate DIR` (no Redux: judge `DIR/<variant>.log` of each selected variant against the current plan and print its record). Exit 0 / 1 (failed run) / 2 (setup error; an output outside `build/`, a symlink or a multiply linked file) / 128+n.

**What `validate` demands.** The result line `PASS steps=N` with N the plan's; the final `done` marker; every planned step logged under its own identity (case, tag, function, arguments - a descriptor argument must equal the last `open`'s return -, delay) with exactly one call, one return whose cycle count starts at the call, an idle line after the return and the serial-port counts; every planned memory look and hash with its address and size; for a wait step the wait line, the stub's hit count and order equal to the probe's `TestEvent` hits and the mask equal to theirs. A run that had to be stopped at the timeout is never a PASS, whatever its result file and log say. Then the event evidence, **replayed in order** (`event_problems`):

- **The setup.** The event-table line and the 8 control blocks read back as opened: indices exactly 0..7 once each, distinct handles `0xF100xxxx`, an aligned RAM table (KUSEG, KSEG0 or KSEG1 form, inside the 2 MiB) whose reported size covers every control block the handles name (`(index + 1) * 0x1C <= size`), each block's class, spec and mode as opened and status busy.
- **The status words, step by step** (from the setup step on). Three independent records per step: the 8 status words **read straight from RAM** at the step's start and end (`evs call` / `evs idle`; not through a breakpoint), the probe's **own count** of the stores it saw per event (`evn`: ready, busy, other) and the `evw` lines (every store to a status word, value decoded from the store instruction). The replay of the lines must alternate ready/busy per event, decode every value (an undecoded or unexpected value is a FAIL, never skipped), end in the state read at the step's end, add up to the probe's counts, and start in the state the step before ended in. Times in the log are non-decreasing.
- **The `TestEvent` hits, one transition each.** In a wait step every hit of the stub must follow, within 2,000 cycles (measured: 13), the last store of that event, which must be the ready-to-busy transition the kernel made for it; two hits cannot share a transition, and a ready-to-busy transition in a wait step with no hit of its own is a FAIL (the previous check counted all earlier ready stores against all earlier hits, so an old, long-cleared delivery could explain a later hit).
- **The B vector, in every step** (the breakpoint is live from the first step): the probe's own count of the `DeliverEvent` and `UnDeliverEvent` calls it saw (`kbn`) must equal the `kb` lines; every call must name an event the stub opened; every `DeliverEvent` must be followed (within 5,000 cycles; measured: 170) by a ready store of a matching event, or find it already ready; every ready store of a software-class event (`0xF4000001`) must be preceded by its `DeliverEvent`. These make the claims "300 `UnDeliverEvent` per `_bu_init` with both cards (156 with slot 2 empty)" and "software delivery passes the B vector, hardware delivery does not" validated evidence: the hardware class has **no** `DeliverEvent` through the vector in any capture (the line printed after each run: `B vector: DeliverEvent F4000001 22, F0000011 0; UnDeliverEvent 4060; ready stores F4000001 22, F0000011 1000`).
- **The vertical blanks, in every step:** the probe's own count (`vsn`) equals the `vs` lines, which are 564,400 +- 1,000 cycles apart, the first within a period of the call and the last within a period of the step's end (a step without any is shorter than a period).

A missing observation is a FAIL; a measured difference is a result. **The sweep** (`tests/test_redux_libcard.py`): for every kind of line the log has (`call ret vs vsn evcbtab evcb evs-call evs-idle evn evw pollhit wait kb kbn sio mem hash idle`), all lines of the kind are removed from the whole log and, separately, from **each step on its own**; and each unrecoverable field (an `evw` value, an `evcb` class/status/spec/mode set to `?`) is blanked in the whole log and in each step on its own: `validate` must fail every time (a listed exception would carry its reason; there is none). The synthetic capture runs it for every variant; with `MML_LIBCARD_REAL_LOGS=build/pc/libcard` the same sweep runs on the retained captures (5 variants, 3,859 deletions and 215 blankings judged, no survivor), the way `MML_LIBCD_REAL_LOG` does for the libcd probe. `redux_libcard.py --revalidate build/pc/libcard --variant V` judges a retained capture against the current plan without Redux. The synthetic fixture also has the review's cases: the write step's deliveries deleted or blanked, every busy store deleted, one hit for two transitions, a hit far from its transition, a doubled store, a start state that is not the last end state, eight copies of one control block, a missing or duplicate index, equal handles, a table at `0xfffffff0` of size 0 or too small or past the end of RAM, a `kb` line deleted or for an event the stub did not open, a `DeliverEvent` without its stores and a software-class ready store without its `DeliverEvent`, a timed-out run with a complete log and exit status 0.

### Measured record

Every number below is read from the retained captures `build/pc/libcard/<variant>.log` of the **final plan** (r2: `present` 117 steps, `swapped` 117, `nocard` 28, `infoq` 42, `loadq` 39), each judged by `validate` (`redux_libcard.py --revalidate build/pc/libcard`) and each run twice: the two raw logs of a variant are **byte-identical** (Redux is deterministic), so the values agree to the cycle, not just to 0.1 tick. Times from the call, in ticks (150 = one vblank; an event time is the kernel's store to the status word, the stub's `TestEvent` hit follows it by 0.3-0.7 tick). "N blanks" for a call or step is a count: the `vs` (vertical blank) lines between its call and its return. "N vblanks" with a decimal is elapsed time in nominal vblank units, ticks / 150 (21,950 ticks = 146.3 vblanks, 147 blanks). The two are not convertible by rounding: the count depends on the phase of the call against the vblank clock, so an elapsed time of x vblanks crosses floor(x) or floor(x) + 1 blanks (`present`'s `open` of an existing file: 307.972 ticks = 2.05 vblanks, 2 blanks; infoq's second `_bu_init`: 22,054.6 ticks = 147.03 vblanks, 147 blanks). Where the difference matters both are given; a model of the timing needs the elapsed time and the phase, not a blank count alone. The variants: `present`, `swapped`, `infoq`, `loadq` have a card in both slots, `nocard` has slot 2 empty. The deliveries and `TestEvent` hits in a blocking call's step (`VSync(72)`, `format`, `_bu_init`, `write`, `read`) are per-step evidence (the status words read from RAM at the step's start and end, the probe's counters, the ordered store lines), the B-vector calls are validated evidence too (the table above's `DeliverEvent`/`UnDeliverEvent` claims: `B vector:` line per variant, e.g. present `DeliverEvent F4000001 22, F0000011 0; UnDeliverEvent 4060`).

| call (slot 1 unless said) | return | events (class/spec) and time | notes |
|---|---|---|---|
| `InitCARD(1)` | 0 (1 on a second call, `infoq`) | none | 0.6 tick |
| `StartCARD` | 1 | none | 0.7 tick; the serial control register written 5 times |
| `_bu_init` | 0 | **both cards (`present`, `swapped`, `infoq`, `loadq`): blocks 21,950 ticks (146.3 vblanks, 147 blanks; infoq's second `_bu_init` 22,055)**: `F0000011/IOE` delivered 74 times (the first at 201.9 ticks, then 300 ticks (2 vblanks) apart: 68 of the 73 gaps, 299 or 301 four times, one gap of 150), `UnDeliverEvent` 300 times through the B vector (75 for each of the four `F4000001` specs); nothing for the other seven; the first `TestEvent` afterwards finds `F0000011/IOE` (idx 4, mask 0x10). **Slot 2 empty (`nocard`): blocks 11,255 ticks (75.0 vblanks, 76 blanks)**: `F0000011/IOE` 37 times (300 ticks apart) and one `F0000011/TIMEOUT` at 11,252.9 ticks, `UnDeliverEvent` 156 times (39 per spec); the first `TestEvent` afterwards finds `F0000011/TIMEOUT` (idx 6, mask 0x40) | the same 147 blanks and 74 events in every both-card capture |
| idle (3 × `VSync(0)`, then 6000 poll rounds: the poll step is 1,131 ticks, 7 blanks) | - | **none**: nothing is delivered with no operation; the pad traffic alone is 6 data-register writes, 8 reads, 14 control writes per vblank (every count below includes it) | baseline |
| `_card_info(chan)`, card present | 1 (accepted) at once (0.1 tick) | **`F4000001/IOE` and `F0000011/IOE` ready together** (the two stores 0.1-0.2 tick apart; `F4000001` also through the B vector: `DeliverEvent(0xF4000001, 0x0004)`, once), at 65.1-301.1 ticks (0.43-2.01 vblanks: the vblank phase of the call decides; the values seen are 65.1-70.0, 88.3, 111.5-112.9, 216.6-219.8, 261.8 and 301.1) | slots 1 and 2 alike; the port counts (pad traffic included) are 10 data writes, 12 reads, 24 control writes when one vblank passes during the step, 16 / 20 / 38 when two do |
| `_card_info`, **no card** (slot 2 empty) | 1 | **`F4000001/TIMEOUT` and `F0000011/TIMEOUT`** at 368.3-368.4 / 411.8-412.0 ticks (2.46-2.75 vblanks); `DeliverEvent(0xF4000001, 0x0100)` | 19 data writes, 25 reads, 48 control writes (3 vblanks); the next `_card_info` on slot 1 (card present, after a `format` of the empty slot) returns 1 with the `IOE` pair at 112.9 ticks |
| `_card_info` straight after a `_card_load` (same channel; six cases: two each in `present`, `swapped`, `infoq`) | **0 (refused)** | one `F0000011/IOE` only, at 260.6-261.6 ticks, no `F4000001` | per channel: infoq's `_card_info` of the other slot in between returns 1. The loads before it were observed for 58.3 (first slot, `present`/`swapped`), 2.31 (second slot, `present`/`swapped`), 64.3 and 66.3 (`infoq`) vblanks, i.e. **not to their end** (the next two rows); if they behave like `loadq`'s loads they were still running. The refusal ends: after infoq's `VSync(30)` (returned after 28 blanks, 4,114 ticks) the call returned 1, and after a `_card_clear` it returned 1 (infoq, 68.3 vblanks after the load call). Reading: **0 while an earlier operation's last event is still outstanding** [A: the rule is inferred from these cases] |
| `_card_clear(chan)` | 1 | `F0000011/IOE` only; no `F4000001`. Kernel store of the ready status at 307.164 / 307.209 ticks (`present`, slot 1 / 2), 307.217 / 307.209 (`swapped`), 308.771 (`loadq`): two blanks in the step; 157.108 ticks (`infoq`): one blank. The `TestEvent` hit follows by 0.3-0.7 tick | one 128-byte sector written. The step that waits for it has 150 data-register writes in `present`, `swapped` and `loadq` (two blanks) and 144 in `infoq` (one blank); without the pad traffic (6 per blank) 138 in each |
| `_card_load(chan)`, both cards, **observed to the end** (`loadq`: a `VSync(0)` before each, then the game's `VSync(72)`, then the wait) | 1 | loads 1a, 2a, 1b, 2b (slot 1, 2, 1, 2): the `VSync(72)` returns after 10,799 ticks (72.0 vblanks, 72 blanks) with `F0000011/IOE` 35 times (the first at 349.0 ticks, then 299.1-300.4 apart), then **`F4000001/IOE` and `F0000011/IOE` (the 36th) 47.2 / 47.3 ticks after it returned: about 10,846 ticks = 72.31 vblanks after the call**; `DeliverEvent(0xF4000001, 0x0004)`; the wait's mask is 0x11 | loads 2c (slot 2, repeated) and 1c (slot 1, after a `_card_clear`): the hardware events start one vblank earlier (199.0 ticks) and the pair is ready at **10,696.4 ticks = 71.31 vblanks, inside the `VSync(72)`** (36 `F0000011/IOE` in it, then `F4000001/IOE`, `DeliverEvent` once); the wait's mask is **0x1** (the kernel itself had stored 0x2000 over the `F0000011/IOE` 101 ticks after delivering it, before the wait began). What separates the 72.31 from the 71.31 loads is not measured [A] (not the slot: both groups contain both slots) |
| `_card_load`, both cards, **not observed to the end** (`present`, `swapped`, `infoq`: the game's `VSync(72)` and the wait only) | 1 | first slot (`present` / `swapped`): the `VSync(72)` returned after 8,660 / 8,509 ticks (57.7 / 56.7 vblanks) with 28 `F0000011/IOE` (the first at 309.6 / 309.7 ticks, 299.1-300.4 apart), then the wait found one more at 47.2 ticks (mask 0x10): 29 events, **no `F4000001/IOE`**, in the 8,745 ticks (58.3 vblanks) from the call; infoq: 31 and 32 events in 9,560 / 9,860 ticks (63.7 / 65.7 vblanks) and one more each (64.3 / 66.3 vblanks from the call), mask 0x10, no `F4000001/IOE` | second slot (`present` / `swapped`): the `VSync(72)` returned after 110.6 ticks (1 blank) with no event, the wait found one `F0000011/IOE` at 198.7 ticks (mask 0x10): 347 ticks (2.31 vblanks) from the call, no `F4000001/IOE`. These loads did not finish within what the plan observed, and no later step shows their `F4000001` |
| `_card_load`, no card | 1 | `F4000001/TIMEOUT` and `F0000011/TIMEOUT` at 411.6 / 411.8 ticks (2.74 vblanks); `DeliverEvent(0xF4000001, 0x0100)` | `VSync(72)` returned after 8,811 ticks (58.7 vblanks); the `TestEvent` after it finds `F4000001/TIMEOUT` only (mask 0x4): the kernel itself stored 0x2000 over `F0000011/TIMEOUT` 149.5 ticks after delivering it |
| `_new_card` | 0 | none | 0.0 tick |
| `_card_write(chan, 0, buf)` after a flush | 1 (0.0 tick) | `F0000011/IOE` only, at 297.3 ticks (1.98 vblanks) | one sector; the `_card_info` after it returns 1 (the `IOE` pair at 88.3 ticks) |
| `firstfile("bu00:*", dir)` | the `dir` pointer, or 0 for none (entry untouched) | blocks 198.8-263.9 ticks (1.33-1.76 vblanks), leaves `F0000011/IOE` ready; **no card: returns 0 after 412.9 ticks, `F0000011/TIMEOUT`** | |
| `nextfile(dir)` | the `dir` pointer or 0 | none; returns at once (0.7-0.8 tick) | |
| `open(name, 2)` on a missing file | -1 | blocks 299.4 ticks, leaves `F0000011/IOE` ready | **no card** (`open` for reading or creating): -1 after 449.9 ticks, `F0000011/TIMEOUT` |
| `open(name, (blocks << 16) \| 0x200)` (create) | **2** (the first free descriptor; the stub's `open`s all returned 2 once the previous was closed) | blocks 1,154 ticks (7.7 vblanks, 8 blanks) for 1 block / 1,452 ticks (9.7 vblanks, 10 blanks) for 2, `F0000011/IOE` 4 / 5 times and `F4000001/IOE` twice (`DeliverEvent(0xF4000001, 0x0004)` twice) | |
| `open(name, 1 or 2)` existing | 2 | blocks 308.0-345.8 ticks (2.05-2.31 vblanks, 2 blanks) | |
| `write(fd, buf, n)` | n (8,192 / 16,384) | **blocks 19,451 / 38,948 ticks (129.7 / 259.7 vblanks, 130 / 260 blanks)**: `F0000011/IOE` 65 / 130 times (65 per 8,192-byte block: 64 sectors + 1) and `F4000001/IOE` once / twice (one per block) | the data is on the card when it returns |
| `read(fd, buf, n)` | n | blocks 19,197 / 38,394 ticks (128.0 / 256.0 vblanks, 128 / 256 blanks), `F0000011/IOE` 64 / 128 times (one per 128-byte sector) | **the bytes read equal the bytes written (FNV-1a of the 8,192 and 16,384 bytes, both slots); a buffer pre-filled with `0xA5` is fully overwritten** |
| `close(fd)` | the descriptor (2) | none, 0.4 tick | |
| `format("bu00:")` | 1 | blocks 10,795 ticks (72.0 vblanks, 72 blanks), `F0000011/IOE` 36 times (300 ticks apart); afterwards `firstfile` finds nothing (0) | **on an empty slot 2 it also returned 1 (16,198 ticks, 108.0 vblanks, 108 blanks, `F0000011/TIMEOUT` 36 times)**, so the return does not say whether a card is there |
| directory entry (`firstfile`/`nextfile`) | | name (20 bytes) at +0, size in bytes at +0x18 (8,192 and 16,384 for 1 and 2 blocks); a call that returns 0 leaves the buffer as it was | |

Event handles: the 8 `OpenEvent` calls returned `0xF1000000`..`0xF1000007`; the control blocks read back with class, spec and mode as opened and status `0x2000` after the enables. Slots 1 and 2 behave alike (`bu00:`/`bu10:`, channel `0x00`/`0x10`).

### What this settles of "Kernel and events"

- **Flag-mode delivery [M]**: a delivery stores `0x4000` in the control block's status word, a `TestEvent` that returns 1 stores `0x2000`; a `DeliverEvent` or a kernel-internal delivery reaches every busy event of the class and spec (the stub's two events of `F4000001/IOE` and `F0000011/IOE` became ready within 0.16 tick of each other).
- **The classes [M], against the study's text**: `0xF4000001` is the **software** card class (the library level: it is the one that passes the B vector, `DeliverEvent(0xF4000001, spec)`; 22 times in `present`: once per `_card_info` and per `_card_load` that completed, twice per `open` that creates, once per 8,192-byte block of a `write`; never for `_card_clear`, `_card_write`, `read`, `format`, `_bu_init`, `firstfile` or `nextfile`), `0xF0000011` the **hardware** class (delivered inside the kernel, not through the B vector: every 300 ticks while a long operation runs (`_bu_init`, `_card_load`, `format`, `write`, `read`: one per 128-byte sector for `write`/`read`) and once for a short one). This is psx-spx's assignment (`F4000001` SwCARD, `F0000011` HwCARD); the M7 study's B.3 had them the other way round.
- **Which spec, when [M]**: card present: `IOE` (0x0004) with every completion, `TIMEOUT` (0x0100) when the slot is empty (after 2.46-2.75 vblanks); `ERROR` (0x8000) and `NEW` (0x2000) were **never delivered** in any run (a fresh card, a formatted card, an empty slot), so what makes them come is still unmeasured [A].
- **The table [M]**: 16 control blocks of 0x1C bytes (the size word at `0x124` is `0x1C0`), found through the word at `0x120`; the HLE's 32 entries are a superset ([A], harmless). The status of a just-enabled event is `0x2000`; handles are `0xF1000000 + lowest free index`.
- **`TestEvent` in a busy loop is how the game waits**: the polling functions never block, so the PC `TestEvent` must move the virtual clock (as the CD layer's `CdSync(1)` poll does, `PC_CD_POLL_TICKS`) or a wait for a card event never ends.
- The vblank-granular delivery means delivery times are a function of the clock, which is the premise of study B.3 ([M] for the vblank phase dependence, 0.43-2.01 vblanks for `_card_info`).

Open (all marked [A] in the report of this task): the exact rule of the `_card_info` refusal and what the game does with the 0; which of 72.31 / 71.31 vblanks a `_card_load` takes (`loadq`) and whether the loads of `present`/`swapped`/`infoq`, not observed to their end, finish at about 72.3 too; the `ERROR`/`NEW` deliveries; the file calls on a corrupted card; `StopCARD`; every duration on a real BIOS; the timing of Redux's own interrupt-driven calls against the game's polling code (the game's own waits are what the HLE must satisfy, to be measured in the game path, not in the stub).

## BIOS random generator

`rand` is the BIOS call A(2Fh) (main's 16-byte wrapper at `0x8007FE50`: `li t2,0xA0; jr t2; li t1,0x2F`), `srand` A(30h). Under `VERSION_PC` the game's `rand` was the host's glibc one
(`nm -D build/pc/pc_game` showed `U rand@GLIBC_2.2.5`), so every random decision of the stage, and the pass the stage rung stops at, depended on the host. Task psxrand r1.

**Survey** (`build/us/main.elf`, the 44 overlay ELFs, `logo.elf`, `objdump -d`; facts only). `rand`: 41 `jal` sites in 16 functions of main and 989 in 32 of the 44 overlays (the stage overlays and
four SHL ones; none in LOGO, SUPPORT or `st01`). **`srand` is never called**: main has 13 `li t2,0xA0` wrappers and none has `li t1,0x30`, no overlay or LOGO has one of its own. The game
therefore runs on whatever state the BIOS holds when it starts. On the rungs of `build/pc/fncov/default.json` `rand` is entered only at the **stage** rung (not boot, title, menu or stage-load);
in the boot smoke it is called 27 times in the first stage (window `0x13`, from three sites of the effect code in `st00`, nine times each).

**Spec.** psx-spx, "BIOS Misc Functions": `rand` advances the generator as `x = x * 41C64E6Dh + 3039h` and returns the 15-bit value `(x / 10000h) AND 7FFFh`; `srand(seed)` changes the current
32-bit value. psx-spx says nothing about the value held at start-up.

**Measurement** (`.venv/bin/python tools/pc/redux_rand.py`, `redux/rand_probe.lua`, `tools/pc/redux/rand_player.S`; `docs/emulator.md`, "BIOS random generator probe"). Black box: our own PS-X EXE
makes the two BIOS calls the way every program does and stores `v0`; nothing of the BIOS is read. Plan: the first 64 `rand()` after the EXE starts, then for 11 seeds (0, 1, 2, 3, 0x7FFF, 0x8000,
0x12345678, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xDEADBEEF) `srand(x)` and 40 `rand()`, `srand(1)` twice with 8 each, and a `rand()` after two `srand` in a row: 536 steps, 14 cases, two runs
that agree. Results, on the BIOS this checkout's Redux loads, **`Scph7001.bin` (SCPH-7001, US, the user's own file in `bin/pcsx-redux`, not OpenBIOS)**:
- every `rand` result of every case equals psx-spx's formula (521 results); `srand(0)` and `srand(0x80000000)` give the same sequence (bit 31 never reaches an output bit);
- `srand` returns nothing (`v0` is whatever the register held; the C side is `void`);
- **start value: `0x00AFB97F`** (found by lifting the 31 observable bits; the first results are `0C90 71E3 427E 7A10 6194 3B38 078B 49FD`); it does not depend on the time since the start (the same 64
  results after a 100,000,000-iteration spin);
- the game's own first `rand()` in a boot from the disc image (LOGO, then `ROCK_NEO.EXE`; `redux_rand.py --game`, the boot smoke with `redux/rand_game_probe.lua`) returns `0x0C90`, and the 27
  calls up to the end of the smoke are the first 27 values of that sequence: nothing draws before the game does, so that is the state the game starts with. `build/pc/rand/game.log` has them.
- **OpenBIOS** (`redux_rand.py --bios bin/pcsx-redux/src/mips/openbios/openbios.bin`): the same formula in all 14 cases, start value **0**. The only difference between the two BIOSes is the start value.

**What differs from Redux's BIOS, and the choice.** psx-spx is silent about the start value, so it cannot decide; the two BIOSes Redux can run differ. **User ruling 2026-10-04: Redux measurements use the user's `Scph7001.bin` (which Redux loads on its own here), documented here and in `docs/emulator.md` ("Which BIOS Redux runs"); a machine without the file falls back to OpenBIOS and a probe says which BIOS it ran on; the PC's start value stays `0x00AFB97F`.** The PC takes the Sony BIOS value
(`PC_RAND_SEED_INITIAL = 0x00AFB97F`, `src/pc/runtime/kernel.h`): it is a retail console's BIOS, and the game was measured to start from it through the disc boot. Whether another retail BIOS
revision holds the same value is not known. `redux_rand.py` now records the loaded BIOS in the evidence of both modes (`build/pc/rand/redux.rand`: a `bios` line; `game.log`: its first line) and forwards `--bios FILE` in both; a game run on OpenBIOS fits the sequence from `0x00AFB97F` and so fails by design (its start value is 0). Changing the value is a one-line change, and a stage's random sequence is a pure function of it (and of the number of earlier calls: none).

**BIOS of the other measured records** (survey 2026-10-04, facts only; the survey is of the tools as they were that day, and from the change of task biosid r1 on, 2026-10-04, **every** Redux tool records the BIOS it ran on in its retained evidence, see `docs/emulator.md`, "Which BIOS Redux runs": records made earlier keep the facts below). `Scph7001.bin` has been in `bin/pcsx-redux/` since 2026-09-26 19:41; the only retained Redux log that
shows OpenBIOS is `build/trace/stdout.log` (2026-09-26 13:34, the loader tracer). Every Redux probe tool was first committed on 2026-10-01 or later, so each ran after the file was there. **No tool writes the BIOS into its own
retained evidence** except `redux_rand.py`; the other tools keep Redux's stdout (which has the `Known BIOS detected` line) only when `--log FILE` is given, and `redux_libcd.py`, `redux_libcard.py`, `redux_libgpu.py`
have no `--log` at all (their probe log never holds Redux's stdout). Retained logs that name the BIOS (all `SCPH-7001 (US) (502224b6)`): `build/pc/gte/redux.log` (2026-10-02, GTE vectors), `build/pc/otmap-redux.log` and the two
`otmap-review-r1*` ones (2026-10-02, OT map), `build/pc/libsnd-redux.log` (2026-10-03, libsnd), `build/pc/rand/redux.log` (2026-10-04). Retained logs that do **not** name it: `build/pc/libgpu/*.log` (2026-10-02),
`build/pc/libcd/main.log` (2026-10-03), `build/pc/kernel/kernel.{log,json}` (2026-10-04), `build/pc/libcard/*.log` (2026-10-04; its run also has its own `pcsx.json`, which was not checked for an effect on the BIOS choice), `build/pc/fncov/pass*.log`
and `default.json` (2026-10-03), `build/pc/ramhash/` and `build/pc/frame/run*.log`, `redux.json` (2026-10-03/04). The records of `docs/pc-port.md` whose numbers can depend on the BIOS: the libgpu record (the BIOS part of `ResetGraph`:
`gp0 000976d0`), libcd (interrupt and event delivery through the kernel; the controller's own timing is Redux's), kernel and events (`ChangeTh`/`CloseTh`/event returns and their order), the memory-card record (event
durations, 71-72 vblanks per `_card_load`), the boot-rung RAM comparison and the m7-timing figures (the BIOS return address `0x80098730` = `0xBFC03D60`, BIOS-written words `D_80090EB8`/`D_80090EC0`, the memory-card
wait before pass 1, vblank placement), the fncov counts (only through that wait) and the generator's start value. The GTE, software-GPU, XA, libsnd and libgte-matrix comparisons do not involve the BIOS. A re-run with the BIOS
recorded (`--log`) would settle each; none was made.

**HLE.** `psyq_rand()` and `psyq_srand(u32)` in `src/pc/psyq/libkernel.c` (BIOS calls, with the other kernel HLE): one 32-bit native `static` state, the formula above. The game's source keeps
`rand()`; `include/psyq/libc.h` maps it to `psyq_rand` under `VERSION_PC` (the pattern of `ccos` in `libgte.h`), and `tools/pc/closure.py` has `psyq_rand` in `NATIVE_ALIASES`: the library function `rand`
(`0x8007FE50`) is HLE'd, its R4 entry is `psyq_rand`, and a reference to the host's `rand` is an error. `nm build/pc/pc_game` shows no `rand`. `psyq_srand` has no game caller (`srand` is not a main
symbol, so no alias or R4 entry); it exists for the tests and a later caller. **Where the state lives:** native, not in `ps1ram`. On the PS1 it is in the BIOS's kernel RAM, which no game code reads
(the survey: no store or load of the game touches it, the game only calls the BIOS), and the kernel pages are excluded from `make pc-ramhash` already, so nothing changes there; a native word keeps
the generator out of the layout the kernel block fixes. `pc_kernel_init` does not reseed (a program start does not reseed the BIOS either); a test seeds with `psyq_srand`.

**Tests.** `pc_threadtest` (`make pc-test`, `make pc-san-test`): the start value's first 8 results, the ANSI C sample sequence for seed 1 (16838, 5758, 10113, 17515, 31051, 5627: the same formula, hand-derived
independently), seeds 0, 0xFFFFFFFF and 0x80000000, reseeding, the 15-bit range over 200,000 draws; `pc_threadtest --rand-replay IN OUT` plays a plan of `op arg` lines. `redux_rand.py` plays the
same 536-step plan through it (`build/pc/pc_threadtest`, built by `make pc`) and compares the 521 `rand` results with Redux's: `MATCH pc (521 rand results equal)`; with `--bios openbios.bin`
the comparison is skipped with a note (the start values differ). `tests/test_redux_rand.py` (plan, model, the start-value search, the setup errors, static checks of the guest and the Lua) and
`tests/test_closure.py` (the alias: HLE, and the error for a direct reference).

**Stage path after.** `tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 0 --timeout 600 --trace-state` still ends at `pc_missing_func: st00:func_80113E10` (140 bytes
asm); by `--frames` bisection the stop moved from pass 4887 (host generator, bisected again on the unchanged tree: 4886 reached, 4887 stops) to **pass 4889** (4888 reached). The stop is the first
effect-spawn draw (`rand() % 6 == 0` in `func_801131D8`) that comes out as a spawn; it is now a function of the measured sequence, not of the host.

## libgte set-up and libsys

M7 task `m7-libgte`: ten boot-rung library calls that had no HLE (study `.team/m7-design-r1-report.md` C.1-C.3, C.5 items 2-3; the boot rung's calls without an HLE went from 27 to 17). `src/pc/psyq/libgte.c` and `src/pc/psyq/libsys.c` are in `libpcrt.a`; the prototypes are `include/psyq/libgte.h` and `include/psyq/libapi.h` (written from the game's use and psx-spx, no Sony header). Values marked [M] were measured once in PCSX-Redux on ROCK_NEO.EXE's own calls (the study; registers and values only, no library code consulted); [A] is an assumption.

| call | PC behaviour | basis |
|---|---|---|
| `InitGeom` | real: seven `ctc2` writes through the PC GTE's register path (`include/gte.h`): `OFX = OFY = 0`, `H = 0x3E8`, `DQA = 0xFFFFEF9E`, `DQB = 0x01400000`, `ZSF3 = 0x155`, `ZSF4 = 0x100` | all seven [M]: OFX, OFY, H, DQA seen to change in the first recording; DQB, ZSF3, ZSF4 were already at those values then (LOGO had called `InitGeom`), and the cold-start probe (`redux_kernel.py --poison-geom`, `d6aefd2`) showed the original overwrites all seven (verdict MATCH) |
| `SetGeomOffset(x, y)` | real: `OFX = x << 16`, `OFY = y << 16` | [M] (0xA0, 0x78 left 0x00A00000, 0x00780000) |
| `SetGeomScreen(h)` | real: `H = h` | [M] (0x180) |
| `rsin(a)`, `rcos(a)` | real: a native C table lookup (below) | [M], 32-bit range |
| `__main` | no-op | **[M]**: the game has no static constructors. Observed: it returned its `v0` unchanged (not a result). Measured by the kernel-call probe (`redux_kernel.py`, `d6aefd2`): 2 instructions, no function entered, 0 RAM stores between entry and return (the earlier evidence, an 8-byte body and no `.ctors` in our ELF, was not conclusive alone). Crt0's other work (EXE load, bss clear) is the PC entry point's (`src/pc/game/pc_main.c`, a later task) |
| `FlushCache` | no-op | [A]: the instruction cache holds code the PC does not run; the two game callers are loaders that flush after a code copy |
| `InitCARD(pad_enable)`, `StartCARD`, `_bu_init` | no-ops | declared `void`; the one call site (`src/main/game_80064060.c`, boot) ignores any result [R]; the boot rung never waits for a card event (study B.3). The memory-card saves (PLAN M7) are a later `libcard` HLE; these three become real there |
| `SetBackColor(r, g, b)`, `SetFarColor(r, g, b)` | real: control registers 13..15 (`RBK GBK BBK`) and 21..23 (`RFC GFC BFC`) = the argument `<< 4` | [M] 307 cases each, edges and 32-bit random |
| `SetColorMatrix(m)`, `SetLightMatrix(m)` | real: control registers 16..20 and 8..12 = the nine halfwords packed as `m00 \| m01<<16`, `m02 \| m10<<16`, `m11 \| m12<<16`, `m20 \| m21<<16`, `m22` (sign-extended); the translation and pad are not read | [M] |
| `SetFogNear(a, h)` | real: `DQB = 0x01400000`, `DQA = -(320 a) / h` (C division, truncating; a 16-bit register) | [M]. **`h == 0`: the original divides by zero and the CPU stops (Redux hangs); the PC aborts with `ps1_fatal`** [A] (native child-process test), no game input reaches it (the game passes 0x180 and the stage's distance) |
| `RotMatrix(r, m)`, `RotMatrixYXZ(r, m)`, `RotMatrixY(a, m)` | real: closed forms of the library's own sine/cosine (`rsin`'s table, with the cosine through the quarter-wave reflection `1023 - i`), results rounded as the original; **no GTE register, no pad and no translation touched**; `RotMatrix` returns `m`, `RotMatrixY` returns `m`, `RotMatrixYXZ` returns nothing. `RotMatrixY` is the Y rotation applied to an existing matrix, any 32-bit angle | [M] 435 + 435 + 366 cases (edges at the quarter and half turns, 16-bit and 32-bit angles) |
| `TransposeMatrix(m0, m1)` | real: the nine halfwords only; in place allowed; returns `m1` | [M] |
| `ScaleMatrix(m, v)` | real: `m[i][j] = s16(((m[i][j] * v[j]) mod 2^32) >> 12)` (arithmetic); the last element is stored as a **word**, so the pad halfword takes bits 16..31 of that value; returns `m` | [M] incl. the pad |
| `MulMatrix0(m0, m1, m2)` | real: **runs the GTE like the original**: RT = `m0` (control 0..4), per column of `m1` `VXY0`/`VZ0`, `MVMVA(sf=1, RT, V0, no translation, lm=0)`, `IR1..3` stored as halfwords (so the sum is `>> 12` and saturated), `m2[2][2]` as a word (the pad takes the sign extension); translation of `m2` untouched; returns `m2`. Leaves RT, VXY0, VZ0, IR, MAC, FLAG as that sequence does | [M] all 64 registers compared |
| `ApplyMatrix(m, v0, v1)` | real: RT = `m`, `VXY0`/`VZ0` = `v0`, `MVMVA(1, RT, V0, no translation, 0)`, `v1` = `MAC1..3` as words (no saturation); returns `v1`. Register state as above | [M] |
| `ApplyMatrixLV(m, v0, v1)` | real: the 32-bit vector is split by sign and magnitude into `hi = sign * (\|v\| >> 15)` (wrapped to 16 bits) and `lo = sign * (\|v\| & 0x7FFF)`; pass 1 `IR = hi`, `MVMVA(sf=0, RT, IR, no translation, lm=0)`, pass 2 `IR = lo`, `MVMVA(sf=1, ...)`; result `(MAC1 << 3) + MAC2` per component; the final IR, MAC and FLAG are pass 2's; returns `v1` | [M] |
| `ApplyMatrixSV(m, v0, v1)` | real: the same sequence as `ApplyMatrix` (RT = `m`, `VXY0`/`VZ0` = `v0`, `MVMVA(1, RT, V0, no translation, 0)`), `v1` = `IR1..3` as **halfwords** (so each sum is `>> 12` and saturated to 16 bits; `v1`'s pad halfword is not written); `v1` may be `v0`; returns `v1`. Register state as `ApplyMatrix` | [M] 389 cases, all 64 registers; the first call the stage rung's PC run stopped at (`pc_missing_lib: ApplyMatrixSV`, st00 `func_80112D14`) |
| `RotMatrixX(a, m)`, `RotMatrixZ(a, m)` | real: `RotMatrixY`'s method about the other axes: two rows of every column mixed with the library's own `(cos, sin)` of `a` (the `1023 - i` reflection), `>> 12` floor, stored as halfwords: X: `m[1][j] = (c m[1][j] - s m[2][j]) >> 12`, `m[2][j] = (s m[1][j] + c m[2][j]) >> 12`; Z: `m[0][j] = (c m[0][j] - s m[1][j]) >> 12`, `m[1][j] = (s m[0][j] + c m[1][j]) >> 12`; the third row, the pad and the translation untouched; no GTE register touched; returns `m` | [M] 366 cases each (edge angles, the 32-bit range, random matrices), all 64 registers |
| `MulMatrix(m0, m1)` | real: `MulMatrix0(m0, m1, m0)` (the product goes into `m0`, `m1` is left alone; `m0`'s translation untouched; returns `m0`; GTE state as `MulMatrix0`) | [M] 380 cases (both buffers looked at, `m0 == m1` included), all 64 registers |
| `SquareRoot0(x)` | real: for `x >= 0`: the table-free integer root the original computes through `LZCR` (`n = LZCR`, `e = n & ~1`, `y = x << e`, the root of `(y >> 24) << 18` shifted by `3 - e/2`); **it leaves `LZCS = x` and `LZCR` changed** as the original does. Not exact (`SquareRoot0(1000000) = 999`) | [M] 659 cases. **Negative `x`: [A]**, the original reads outside its table (`INT_MIN` gave 31952, not a function of the top byte) and the PC stops with `ps1_fatal` (tested in a child process for `-1` and `INT_MIN`); the game passes sums of squares |
| `ratan2(y, x)` | real: a 1,025-entry table **computed on first use** in `libgte.c` (no array of the library's results is kept in the repository: `docs/legal.md`; `floor(atan((i + 0.367) / 1024) * 2048 / pi + 0.505)`, a formula that reproduces every measured entry with the value nearest an integer 0.0005 away; the libm of another host could differ in principle, so the plan keeps the exhaustive comparison), index `floor(min * 1024 / max)` (from `min >= 2^21`, where `min << 10` stops fitting 32 bits: `min / (max >> 10)`, [M] 6,612 cases, 24 tell the rules apart) on the 32-bit absolute values (`INT_MIN` stays negative as in the original, measured on 16 combinations), then the octant and quadrant folds; no GTE register touched. **`max == 0`** (all [M], the game's library in PCSX-Redux (BIOS not recorded), not a console; the mechanism inside the library is not known): `(0, 0)` returns 0, seen passively in the game's own calls at the title scene (every frame while the camera stands still; no exception raised) and actively by the probe stub calling the EXE's library; `(0, INT_MIN)` and `(INT_MIN, 0)` did not return in the probe stub (the runs timed out), and the PC aborts with `ps1_fatal` | [M] the default plan's cases incl. **every** `(i, 1024)`, `i = 0..1024` (the whole table, so a host whose libm rounds differently fails `make pc-gtemat`; `tests/test_redux_gtemat.py` checks the plan reaches all 1,025 ratios) and the 2^18..2^25 range; `(0, 0)` is a plan case, the `INT_MIN` stop is tested natively (child process) |
| `OuterProduct0(v0, v1, v2)` | real: RT saved (control 0..4), RT = diag(v0) as the library lays it out (control 0, 2, 4 = the low halfwords of `v0`), IR1..IR3 = `v1`, `gte_op(0)`, `v2` = MAC1..3 as words (its fourth word is not written), RT restored; FLAG, IR, MAC are the command's | [M] 3,090 cases, all 64 registers |
| `NormalColorCol(v0, v1, v2)` | real: VXY0/VZ0 = `v0`, RGBC = `v1`'s word, `gte_nccs()`, `v2` = the new RGB2 word | [M] 3,040 cases, all 64 registers |
| `VectorNormal(v0, v1)` / `VectorNormalS(v0, v1)` | real, [M]: IR1..3 = the low halfwords of `v0`'s components, SQR, S = MAC1+MAC2+MAC3 (32-bit signed), LZCS = S, `n` = LZCR, `IR0 = vnorm_table[((S << (n & ~1)) >> 24) - 64]` (192 entries computed on first use as `isqrt(2^30 / idx)`, integer arithmetic, equal to `floor(32768 / sqrt(idx))` for every index; the plan reaches every index 64..255, checked by `tests/test_redux_gtemat.py`; nothing of the library's results is stored), IR1..3 reloaded, GPF, result = MAC >> ((31 - n) >> 1); words (`VectorNormal`, returns S, fourth word untouched) or halfwords (`VectorNormalS`, void). Registers left changed: IR0..3, RGB0..2, MAC1..3, IRGB, ORGB, LZCS, LZCR, FLAG. **A zero sum (hang) or a sum of 2^31 and more (overflow trap) is never planned; the PC stops with `ps1_fatal`** [A] (tested natively in a child process: zero, wrapped-to-zero and `32767 x 3`) | [M] 4,712 / 4,708 cases, every table index 64..255, every `n`, components beyond 16 bits |


**libgte functions still without an HLE** (survey of the `jal` sites in `main.elf` and the 44 overlay ELFs, 2026-10-04; callers by overlay): `MulMatrix2` (shl_09, st06, st1a), `SetRotMatrix`, `SetTransMatrix`, `RotTrans`, `OuterProduct12`, `catan`, `ccos` (`psyq_ccos`): game code in main only, none entered up to the stage rung's coverage run. `ApplyMatrixSV` (st00 6, st02 6, st16 4, st1a 5, 6 more overlays), `RotMatrixX` (st00 2 and 8 more overlays), `RotMatrixZ` (12 overlays, not st00) and `MulMatrix` (12 overlays and main) were the ones the stage path reaches or sits next to; they have an HLE now.

**The matrix calls and the GTE.** `make pc-gtemat` (below) compares, for every case, the return value, **all 64 GTE registers after the call** and the buffers the case looks at, with the original library in PCSX-Redux. Registers a call leaves changed are part of the contract ("[M] all 64 registers"): a later game command may rely on a loaded RT. The PC GTE and Redux's differ in the acknowledged classes of `config/pc_gte_acknowledged.yaml`; none of them showed in these 19 functions' 66,605 cases (`--count 3000 --seed 23`).

**`make pc-gtemat`** (`tools/pc/gtemat_check.py`; needs `make`, `make extract` and `make redux`; not part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`): `tools/pc/redux_gtemat.py` boots the built `ROCK_NEO.EXE` in Redux, its crt0 runs, and a stub of ours (`tools/pc/redux/gtemat_stub.S`) calls one library function per step with our arguments and a GTE register image (`redux/gtemat_probe.lua` logs the 64 registers before and after, `v0`, and the buffers). `pc_libgtetest --replay IN OUT EXE` plays the same plan through the HLEs (the library's own sine table from the extracted EXE, SHA-1 checked), the wrapper compares per function: `MATCH <fn>: N cases` or `DIFF <fn>: first at <case tag>: ...`, then a negative control (a changed register word must be reported). `--reuse-redux` re-judges a change of `src/pc/` against the kept recording (its identity: the Redux binary, probe, stub, the booted `build/us/ROCK_NEO.EXE`, whose SHA-1 must be the original's or the run is exit 2, the addresses resolved from `build/us/main.elf` and the plan; a change of the HLEs is not part of it). Output only under `build/pc/gtemat/`. Last line `pc-gtemat: PASS (...)` / `FAIL (...)`.

**`rsin` / `rcos`.** The library's table is a quarter wave in main's data: 1,025 `s16` at the data symbol `D_80092348` (the generated `syms.ld` places it in `ps1ram` at the PS1 offset; splat's name, no C object owns it yet, so the name moves with the data's conversion). Entry `i` is `round(4096 sin(2 pi i / 4096))` for `i = 0..1024`, so `[1024] = 4096`. The rule: `x = a & 0xFFF` (the angle as an unsigned 32-bit value, 4,096 steps per turn, so a negative or oversized angle wraps); `x <= 1024` reads `t[x]`, `x <= 2048` reads `t[2048 - x]`, `x <= 3072` reads `-t[x - 2048]`, else `-t[4096 - x]`; `rcos(a) = rsin(a + 1024)`, the addition wrapping unsigned. **Derived from observation, not transcribed:** the original `rsin`/`rcos` were run in a throwaway interpreter (scratch only, nothing kept) on every angle in -9000..8999, the 32-bit extremes and 20,000 random 32-bit angles, and each result compared with this rule applied to the table's bytes: no difference. The table equals round-to-nearest `4096 sin` at all 1,025 entries (checked in the scratch run), so a `sin()` formula would agree today, but the lookup reads the table: no dependence on the host libm's rounding, and the data stays the one thing the lookup and the game share. The return type is `s32` (the game passes 0..8191 and uses the 4.12 result).

**Tests.**
- `pc_libgtetest` (`src/pc/libgtetest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a` and `syms.ld`, no game data): the set-up calls from a state where the seven registers hold garbage and the others distinct values, every control register read back through `pc_gte_cfc2` (the seven written ones equal the table above, the other 25 unchanged; a second `InitGeom` changes nothing more; `SetGeomOffset` with the game's values, signs and the extremes; `SetGeomScreen`); the no-ops assigned to pointers of the declared types and the GTE untouched; `rsin`/`rcos` on a table **built in the test and written through the library's own symbol** (round-to-nearest of the sine, then a pseudo-random table that is no sine at all, so the lookup must read the table): every input -20000..20000, the 32-bit edges and 20,000 random angles against a reference built differently (a full 4,096-entry sine mirrored out of the same quarter table), and by-hand spot values. Four mutations of `libgte.c` (a quarter turn off by one, a missing negation, a shift by 15, a wrong `H`) each fail it.
- `make pc-gtelib` (`tools/pc/gtelib_check.py`; needs `make extract` and `make`; not part of `make`, `make check` or `make pc-test`; part of `tools/ci_local.sh --pc` and `make pc-san-test`): `pc_libgtetest --real EXE OUT` loads ROCK_NEO.EXE's text into `ps1ram` (so the library's own table is in place) and writes `(angle, rsin, rcos)` for 36,876 angles: -16384..16383 (eight turns, negative included; the game passes 0..8191), 12 edges, 4,096 pseudo-random 32-bit angles. The wrapper reads the table's address from `build/us/main.elf` and its 1,025 halfwords from `extract/us/disc/ROCK_NEO.EXE` at run time (the EXE's SHA-1 per `config/disc.us.yaml`), builds the reference, and compares; three mutated references (an entry off by one, the third quadrant not negated, the cosine one step short of a quarter turn) must each differ, or the comparison proves nothing. The result file is under `build/pc/gtelib/` (derived values, gitignored); the log and the output name angles and counts, never table values; the output-path rules are `pc-cd`'s (`cd_check.under_build`, a no-follow log, a result file removed first if it is a plain single-link file, else a setup error). Tests of the wrapper and, on a synthetic EXE built from the formula, of the C side: `tests/test_gtelib_check.py`.

**What retires the assumptions.** DQB, ZSF3 and ZSF4: the cold-start probe (study task 3, C.5 item 2) ran the original `InitGeom` after garbage was written to the registers: all three overwritten (`d6aefd2`), now [M]. `__main`: study task 3 (`redux_kernel.py`, the kernel-call probe) also counts the functions entered and the RAM stores made between `__main`'s entry and its return in Redux (facts only); retired by `d6aefd2`: no function entered, no store, so the PC needs no constructor list (had either shown one, it would). (The M7 task list lives in `.team/m7-design-r1-report.md`, not in the repo, so the item is recorded here.) `FlushCache`: nothing to measure (it has no effect on the PC); it only matters if the PC ever runs code it loaded. The card calls: the `libcard` HLE and its Redux probe (study B.3, task 19).

## libsnd/libspu stubs

M7 task `m7-sound` (study `.team/m7-design-r1-report.md` C.4, C.5 items 1 and 4, Decision 3; the user chose option (a): API-boundary stubs, no audio). `src/pc/psyq/libsnd.c` and `src/pc/psyq/libspu.c` (two files: the headers and the library's own split are the same; one holds the bank state, the other four SPU calls) are in `libpcrt.a`; the shared record is `src/pc/runtime/snd.h` (private to the runtime and its tests: per call a count and the scalar arguments of the latest call, `pc_snd_reset`, the reserved-voice count and the bank table's state for the tests). Prototypes: `include/psyq/libsnd.h` (existing; **two hunks added**: `s32 SsUtGetVagAddr(s16 vab, s16 tone)` and `void func_80070974(s32 arg0)`, exactly as `src/main/game_80017618.c` declares them locally, and `SsVabTransCompleted` now returns `s16`: the original's `v0` was 1 and the game ignores it, so no PS1 codegen changes: `make check` is the proof) and the new `include/psyq/libspu.h` (`SpuSetKey`, `SpuGetKeyStatus`, `SpuSetKeyOnWithAttr`, written from the game's use; no game TU includes it, the game declares `SpuSetKeyOnWithAttr` locally). All 24 calls the boot, title and stage rungs make without an HLE are covered: the boot rung's calls without an HLE went from 17 to 0 (title and menu 37 to 15, stage 42 to 18; the 15 left are the libgte matrix calls, a later task). Nothing is played, nothing models the SPU or the sequencer; state is native and holds no pointer (C8).

**The probe.** `tools/pc/redux_libsnd.py` + `redux/libsnd_probe.lua` (`docs/emulator.md`, "libsnd probe") run the original library in PCSX-Redux under the boot smoke (title, New Game menu, first stage, 450 live frames): every call to the 24 functions with `a0..a3`, the caller (game or library code), `v0`; at each `SsVabOpenHeadSticky` the header's size and count fields as numbers (never bytes), the bytes the call changed in the head in place (offset ranges), and every later load from the head by game code or library code (offsets, widths, counts). One run: 5,576 calls, 7 bank opens, no probe error. **Game-code calls per smoke state** (the library's own 2,598 `SpuSetKey` calls are left out; the PC build has no library code):

| state | calls by the game |
|---|---|
| boot (the logo state, up to the title overlay) | `SsInit`, `SsSetTableSize`, `SsSetTickMode`, `SsSetSerialAttr`, `SpuSetEnv`, `SsStart`, `SsSetReservedVoice`, `SsUtSetReverbType`, `SsUtReverbOn`, `func_80070974` once each; `SsSetSerialVol` 142, `SsSetMVol` 141, `SsSetStereo` 141; `SsVabOpenHeadSticky` 2, `SsVabTransBodyPartly` 236, `SsVabTransCompleted` 236 |
| title | none |
| menu | `SsSetSerialVol` 155, `SsSetMVol` 256, `SsSetStereo` 256; `SsVabOpenHeadSticky` 2, `SsVabTransBodyPartly` 236, `SsVabTransCompleted` 236, `SsVabClose` 2; `SsUtKeyOffV` 2, `SpuGetKeyStatus` 2, `SpuSetKeyOnWithAttr` 2, `SsUtGetVagAddr` 2 |
| stage (the load) | `SsSetMVol` 26, `SsSetStereo` 26, `SsUtSetReverbType` 1, `SsUtReverbOn` 1, `SpuGetKeyStatus` 2, `SpuSetKeyOnWithAttr` 2, `SsUtGetVagAddr` 2 |
| live (450 frames) | `SsSetSerialVol` 89, `SsSetMVol` 219, `SsSetStereo` 219; `SsVabOpenHeadSticky` 3, `SsVabTransBodyPartly` 162, `SsVabTransCompleted` 162, `SsVabClose` 1; `SsUtKeyOffV` 2, `SsSetRVol` 1, `SsUtSetReverbDepth` 1 |

Two corrections to the study: `SsSetReservedVoice` is called **once** (`0xF`, returns 15) and the game ignores the result (a statement in `func_8001AEF0`; the study had it compared, and "later calls return 1" was not reproduced); and the 900 `SpuSetKey` calls per 450 live frames are the library's own (it calls the SPU library itself), not the game's `func_8001B314`, which made no call in these phases.

**Contract table.** Source: [M] recorded in Redux by the probe, [R] the game's own call site, [P] the public VAB layout, [A] an assumption. A call is recorded (count and scalar arguments) and answered; `tools/pc/libsnd_check.py` (`make pc-libsnd`) replays the recorded calls through the stubs and compares each return with Redux's.

| call | stub | source | assumption and what retires it |
|---|---|---|---|
| `SsInit`, `SsSetTableSize`, `SsSetTickMode`, `SsSetSerialAttr`, `SsSetSerialVol`, `SpuSetEnv`, `SsStart`, `SsSetMVol`, `SsSetStereo`, `SsUtReverbOn`, `SsUtSetReverbDepth`, `SsSetRVol` | void, record, nothing happens | [R] statements in `func_80019DE0`, `func_8001AEF0`; [M] the original's `v0` after them was a leftover register (60, 5, a stack address, 0, 1), not a result | none: no result exists; retired by the SPU model (D9, real sound) only as far as the effect |
| `func_80070974(0)` | void, record, no effect | [R] statement in `func_8001AEF0` before `SsSetReservedVoice`; name kept (the library's own reset of the voice table, named by its address) | [A] nothing in game code reads the tables it writes ([R] no reference to them); the SPU model |
| `SpuSetKey` | void, record, no effect | [R] one caller, `func_8001B314` (asm); [M] no game call in the recorded runs (the library's own 2,598 calls) | [A] no voice runs; the SPU model or a run that reaches `func_8001B314` |
| `SsSetReservedVoice(n)` | records `n`, returns `n` | [M] `(15)` returned 15, the only call; [R] ignored | [A] any other argument: the original probably refuses a count above the 24 voices (`-1`); no game call passes more than 15. A probe with other arguments |
| `SsUtSetReverbType(t)` | returns `t` | [M] `(0)` returned 0 at boot, `(2)` returned 2 at the first stage; [R] ignored | [A] an unknown type probably returns `-1` |
| `SsUtKeyOffV(v)` | returns 0, stops nothing | [M] 0 on all 4 calls; [R] `func_8001B2F0` returns nothing | none for the value; the SPU model for the effect |
| `SsVabOpenHeadSticky(addr, id, sb_addr)` | for an acceptable head returns `id` and remembers the bytes the transfer expects; else `-1` | [M] 7 calls, ids 0, 2, 3, 4 returned the id; the game keeps the result and compares it with the transfer's | **[A] the reject rule and value** (`-1` for: id outside 0..15, no `pBAV` form word, 0 programs or more than 128, 256 VAGs or more, file size below the head's): no game call fails and nothing measured it. Retired by a probe that opens a damaged head. The `addr` is a host pointer on the PC, read with explicit little-endian loads, aborting if the head is not inside `ps1ram` |
| `SsVabTransBodyPartly(buf, size, id)` | `-2` until the bytes passed over (the sum of `size`) reach the body, `id` on the call that does; `-1` for a bank not open or `size <= 0` or a call after the end | [M] 634 calls for the 7 banks: the count for each is exactly ceil(body / 0x800), every call is 0x800 bytes (below); [P] for the body size | **[A] other sizes and the calls after the end**: the game always passes 0x800, so the sizes are not measured; the stub's rule (bytes accumulate; the last call may be partial) is the natural one. Retired by a probe that passes other sizes. The buffer is not read |
| `SsVabTransCompleted(m)` | returns 1 | [M] 1 on all 634 calls; [R] a statement in `func_8001BB4C`, ignored | none |
| `SsVabClose(id)` | closes the bank, void | [R] a statement, ignored | [A] closing a bank that is not open is ignored |
| `SpuSetKeyOnWithAttr(&attr)` | void, records the record's first two words (voice mask, field mask) | [R] ignored; [M] the first word is the voice mask | no voice starts; the SPU model |
| `SpuGetKeyStatus(mask)` | returns 0 | **[A] 0 = voice off**; [M] the original returned 0 three times and 1 once | see the proposal below |
| `SsUtGetVagAddr(vab, tone)` | returns 0 | **[A]**; [M] the original returned SPU memory addresses (36,192, 90,752, 36,192 and 336,512), [R] the game stores the value into a stack record whose only reader is `SpuSetKeyOnWithAttr` | no SPU memory is laid out; the SPU model (D9). Listed in `config/pc_libsnd_acknowledged.yaml` |

**The VAB layout and the transfer count** (public format [P], every number confirmed by the 7 opens; sizes and counts only). The head: a 32-byte header (form word `pBAV` at 0, file size at 0x0C, programs `ps` at 0x12, tones at 0x14, VAGs at 0x16), 128 program records of 16 bytes (to 0x820), 16 tone records of 32 bytes for each program (`0x200 * ps`), then 256 halfwords, the size of each VAG in units of 8 bytes; the head ends after that table: `hsize = 0xA20 + 0x200 * ps`. The body (the VAGs) is `file size - hsize`, and on all 7 banks it equals 8 times the sum of the table. The recorded banks (ps 3 to 7, 10 to 35 VAGs, bodies of 59,296 to 337,104 bytes) took 71 (id 0), 165 (id 3), 36 (id 2), 29 (id 3 again) and 97 (id 4) calls (banks 0 and 3 are opened twice, at boot and in the menu: 7 opens in all), each ceil(body / 0x800): 234 `-2` returns plus the final `id` in the 236 calls of the boot's or the menu's two loads. The stub sums the table when the bank is opened (so the number of calls follows from the header in `ps1ram`, not from a constant) and counts the bytes of each call down. The game copies the next 0x800 bytes into its staging buffer between the calls, so an immediate `id` would change what the RAM comparison sees; this does not.

**Decision 3, the head rewrite.** The original `SsVabOpenHeadSticky` rewrites the head in place: 534 to 584 bytes per bank, all between offsets 0x28 and 0x81B (in the 128 program records, up to bytes 8 to 15 of each 16-byte record). The probe's head-read measurement (a Read breakpoint on the head from the open to the `SsVabClose`, each load classified by the pc: library text or game): **the game's own loads of a head are 7 per sound start, 1 to 4 bytes wide, all inside one tone record** (the tone records start at 0x820 and are 32 bytes each; the loads are at bytes 2 to 0x17 of the record: 0x862-0x877, 0xCE2-0xCF7 and 0xC22-0xC37 for the records the menu and the first stage's load start) in the menu and the stage's load, and **none at all in the live frames**; the title has none. The rewritten range is below every one of them. The library's own loads (offsets 0 to 7 and the program records) are not run on the PC. **Recommendation: (a) is enough for the title, the menu and the first stage; (b) is not needed.** Two consequences for the RAM comparison (`make pc-ramhash`): the heads sit at `VAB_AREA + id * 0x1820` (0x8014B000 to 0x801528A0, five slots), and after an open the 534-584 bytes of each head differ between the PC and Redux; those pages need an exclusion (H.2 class `sound-staging` in `config/pc_ram_excluded.yaml`) unless (b) is built; I did not add one (not in the task, and the PC does not reach the opens yet). (b) becomes necessary only if a later game path reads program records (function `func_8001A744` reads tone records through a pointer, [R]; the SUPPORT overlay and other stages are not measured).

**`SpuGetKeyStatus`, a proposal.** The one nonzero return (1) came in the first stage's load, for a voice the menu keyed on and nothing keyed off (`SpuSetKeyOnWithAttr`'s voice mask 0x20000 two phases earlier). The game's path after the call is the same as with 0 (it only lets a lower-priority command lose when the voice is keyed on). A 24-bit shadow, set by `SpuSetKeyOnWithAttr`'s voice mask and `SpuSetKey(1, mask)`, cleared by `SpuSetKey(0, mask)` and `SsUtKeyOffV`, reproduces all four recorded values; it is not built (the user's option (a), and the title and menu do not need it). The contract check lists the one difference (and the four `SsUtGetVagAddr` ones) in `config/pc_libsnd_acknowledged.yaml` with their reasons; a count that changes is a failure.

**Tests.**
- `pc_sndtest` (`src/pc/sndtest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a`, no game data, no SDL3): every stub's return and recorded arguments on hand-derived cases; `SsVabTransBodyPartly`'s count on synthetic heads built from the layout above: a body of exactly 0x800 (1 call), 0x808 (2), 0x7F8 (1), 0x1000 (2), three VAGs adding up to 0x808 (2), the smallest (8 bytes: 1), no VAG at all (1), and two bodies that mimic the game's own sizes (71 and 165 calls); two ids interleaved (the counts and the `-2`s are per bank, the bank that finishes first is not disturbed by the other); other sizes (0x1000 twice, size 0 and negative refused); the reject cases (id out of range, wrong form word, 0 and 129 programs, 256 VAGs, a file one byte below its head, a failed open leaving an open bank alone); the head untouched by open, transfer and close (Decision 3 (a)); the reserved-voice rule; the names table; a head outside `ps1ram` aborts with a message. `pc_sndtest --replay IN OUT` is the C side of the contract check.
- `make pc-libsnd` (`tools/pc/libsnd_check.py`; needs the probe's `build/pc/libsnd/libsnd.json`, so `make redux` and one run of `tools/pc/redux_libsnd.py`; not part of `make`, `make check` or `make pc-test`): writes the game-code calls of the recording as `replay.in` with, before each open, a synthetic head built from the probe's numbers (programs, VAGs, the table's sum, the file size) at the recorded address in a scratch `ps1ram`, runs `pc_sndtest --replay`, and compares every return in the width of the stub's C type; the stubs that return nothing are listed as "return ignored". One run: 2,978 game calls, 1,290 returns compared, 1,285 equal, 5 acknowledged; the exit is 0 (equal or acknowledged), 1 (`call #N name: ours X Redux Y`) or 2 (setup). An acknowledgement (`config/pc_libsnd_acknowledged.yaml`) names the count, the one value the stub may return and the reference values it may differ from (`SpuGetKeyStatus`: stub 0, Redux 1; `SsUtGetVagAddr`: stub 0, Redux nonzero): a changed stub return with the same count is a DIFF. The probe (`redux_libsnd.py`) fails a log in which any call has no recorded return and refuses an existing output that has another hard link. Output only under `build/pc/libsnd/` (the `pc-cd` path rules). Tests: `tests/test_libsnd_check.py` (includes the whole check on a synthetic recording through the real stubs when `pc_sndtest` is built) and `tests/test_redux_libsnd.py` (the probe's parser, validation, analysis and runner with Redux mocked, static checks of the Lua file).

**`make pc-game` after this task.** The game's `main` now runs `__main`, the sound set-up (`func_80019DE0`: `SsInit`, `SsSetTableSize(4, 4)`, `SsSetTickMode(1)`, `SsSetSerialAttr(0, 0, 1)`, `SsSetSerialVol(0, 127, 127)`, `SpuSetEnv`, `SsStart`: each recorded once with the arguments Redux saw) and enters its frame loop, where it spins on `Frame_vsync_count[0] < lim` (`src/main/game.c`, `func_80011C90`): `pc-game: FAIL (no exit within 20 s: hang)`. That is the vblank (the clock's vblank callback is not driven by a game thread yet): the idle hook, M7 task 12. No `pc_missing_*` stop remains before it.

## Function coverage

Which functions the game executes on its way to the title screen, the New Game menu and the first stage, as a repo tool
(`tools/pc/redux_fncov.py`, `redux/fncov_probe.lua`; `CLAUDE.md` has the command row, `docs/emulator.md` "Function coverage probe" the
mechanics). It exists so the D4' choice of the first PC milestone (`docs/PLAN.md`) rests on a count anyone can repeat, and so a later run
can be compared with this one (`--json`). Tags: **[M]** measured by the committed command; **[S]** read from the built ELFs and the C
sources. Names, counts, sizes and addresses only.

**Measured at `429e228`** (2026-10-02, before the decomp merge `b03bb82`): the source classification, the asm / C counts, the asm bytes and the size buckets below describe that tree, not today's (functions have been decompiled since; the entered sets do not change). Re-run the tool for current numbers.

**What is counted.** [S] The universe: 1,147 game functions of main (982 still `INCLUDE_ASM`), 20 of `st01` (all asm), 519 of `st00`
(504), 42 of SUPPORT (39), and 538 library functions in main's `.text` envelope, 134 of which game or overlay code calls directly (`jal`/`j`
in `objdump -d`; library code calling library code is not counted). "Game function" means a function symbol that a `main/*` (or
`<overlay>/*`) unit of `objdiff.json` defines, "library" the rest of main's function symbols; asm / FUNCTIONAL / C is `tools/progress.py`'s
classification of the unit's source. [M] One Exec breakpoint per entry (1,860 addresses, four passes of 465: LuaJIT's callback limit), counted
per (smoke state, `Game_stage`, word at `0x80100000`) while gp is ROCK_NEO's. **"Has HLE"** is a rule, not a list: the library function's
name is a non-static function defined at file scope in `src/pc/psyq/*.c` (43 names today, 34 of them among the 134 called).

**Result** [M] (`redux_fncov.py`, default, 4 passes, ~7.5 min wall, smoke PASS in every pass, title @f1805 menu @f2316 stage @f2368 in all four,
so the passes agree and nothing below is run-to-run noise). Each rung includes the earlier ones; "menu" here is the one frame in which
the smoke sees the menu flag (the dwell run is below):

| rung | game functions entered | asm / C | asm bytes | asm by size (≤64 / 65–200 / 201–400 / 401–1000 / >1000) | library entered: with HLE / without |
|---|---|---|---|---|---|
| boot (LOGO state: ROCK_NEO up to the title overlay's load) | 85 (main 85) | 67 / 18 | 19,776 | 12 / 28 / 17 / 6 / 4 | 28 / 35 |
| title (PRESS START) | 249 (main 235, st01 14) | 215 / 34 | 79,084 | 30 / 74 / 57 / 33 / 21 | 32 / 55 |
| menu (flag frame) | 250 | 216 / 34 | 80,448 | 30 / 74 / 57 / 33 / 22 | 32 / 55 |
| stage-load (STAGE state, title overlay still loaded) | 254 | 220 / 34 | 81,504 | 30 / 76 / 58 / 34 / 22 | 32 / 55 |
| first stage (1,200 live frames) | 329 (main 272, st01 14, st00 43) | 290 / 39 | 109,072 | 49 / 99 / 68 / 44 / 30 | 32 / 61 |

**With the menu held** [M] (`--menu-dwell 300`: 300 vsyncs with no input once the menu flag appears; the passes agree again, title @f1805 menu
@f2316 stage @f2668, the stage 300 vsyncs later): every rung has the same counts as above. The 56 functions the dwell executes (196,162
entries) were all entered before it, so **the title screen and the New Game menu are one milestone in code terms: the menu adds exactly one asm
function to the title screen, `func_8001456C` (1,364 bytes), the one the menu's single flag frame already shows.** The four asm functions
that appear after the CROSS with the title overlay still loaded (`func_80018050` 132, `func_800180D4` 256, `func_800194C4` 476,
`func_800196A0` 192 bytes) belong to the stage load. The first stage adds 75 functions (70 asm, 27,568 bytes), 43 of them in `st00`.
Inside the one phase STAGE one function differs between the two runs (asm 83 / C 16 without the dwell, 84 / 15 with): that phase is the stage
load, whose timing the dwell moves; the rungs are the same.

**Limits.** One run in which nobody plays: the first stage's opening (20 s), the title opening, a START tap. The counts are a lower bound for
what a stage needs, not the cost of "a stage". An entry probe does not see a function entered only by a jump into its middle, and library
functions the game reaches only through other library functions or through a function pointer are not listed (only direct calls from game code).
A function not entered is not shown to be unneeded. "Without HLE" says no PC runtime function of that name exists; it does not say a stub would
be safe (the libsnd calls return values some callers use, D9). In the output, "entries at an address that is no function of the overlay loaded
then" are hits at an address that is an entry of the *other* stage overlay (both are linked at `0x80100000`), i.e. the loaded overlay is
mid-function there: 14,551 in the MENU phase and 817 in LIVE in the default run, none counted as a function.

Pure-Python parts and the runner with Redux mocked: `tests/test_redux_fncov.py`.

## Closure

Which functions the PC game program needs and what stands in for the ones that are still assembly (M7 study task 8, `.team/m7-design-r1-report.md`
D.4, E and G.1; D-M7 in `docs/PLAN.md`). Under `VERSION_PC` `INCLUDE_ASM` is empty, so every function that is still asm is an undefined symbol of
`libgame.a`. `tools/pc/closure.py` reads what the link needs and writes the C that satisfies it, so the program links on every commit and stops, loudly,
at the first function that is not C yet. Tags: **[S]** read from the build tree, **[M]** measured by running the command named.

**What is generated.** [S] `build/pc/closure/` holds three files, each rewritten only when its content changes (the ninja rule has `restat`, so an
unchanged result relinks nothing): `stubs.c`, `r4_main.c` and `closure.json` (schema 1: inputs, the entry, counts, the walk, the stubs with
index/address/size and whether C code refers to them, the external symbols by class, the library names by class, and every game function with
address, size, tier and kind; no timestamps, no host paths, sorted). `stubs.c` and `r4_main.c` are compiled with the runtime's flags plus `-fno-builtin
-foptimize-sibling-calls` into `libpcstubs.a`. A generated file is a build product under `build/`, never committed.

**The inputs.** `libgame.a` (symbols and relocations of each member; the archive has the 14 main objects and the 44 overlay objects, several of them
named `text.o`, so the reader keeps every member and does not look names up), `libpcrt.a` (what the runtime defines), `build/us/main.elf` (function
symbols, addresses, sizes; the data symbols as `gen_syms.py` reads them), `objdiff.json` (which `main/*` units are game code, the rest of main's
function symbols are the Psy-Q library), the tier of each function from the C sources (`tools/progress.py`'s scan through `redux_fncov.source_tiers`: never
from the function-coverage JSON, whose tiers are the ones of the day it was measured) and the HLE rule of `redux_fncov.hle_names` (a non-static function
defined at file scope in `src/pc/psyq/*.c`; `closure.py` reuses it, there is no second implementation).

**The walk.** [S] The objects are built with `-ffunction-sections -fdata-sections` and linked with `--gc-sections`, so what the link needs is the part
of the relocation graph reachable from the roots, not every undefined symbol of every member. The roots are the sections of the game functions that are C
(a function is C when its tier is FUNCTIONAL or MATCHING: everything the R4 table points to), the entry symbol `main_TEXT_START` (a marker aliasing
`func_80011C90`, the game's `main`) and `--root NAME` if given. Every undefined symbol reached is classified:

| class | what | treatment |
|---|---|---|
| runtime | defined by `libpcrt.a` (the HLE, the kernel, the GTE...) | nothing; a name both archives define is an error |
| data | a main data symbol (`D_8...`, `jtbl_*`) | nothing: `syms.ld` provides it at `ps1ram + offset` |
| libc | a host libc function (`memcpy`, `memset`...; read from the host's libc, ifuncs included) | nothing |
| toolchain | `__asan_*`, `__ubsan_*`, `__stack_chk_*`... | nothing |
| asm | a game function of main whose tier is asm | a stub in `stubs.c`: `pc_missing_func(i)` |
| lib-nohle | a Psy-Q library function of main with no HLE | a stub in `stubs.c`: `pc_missing_lib(i)` |
| anything else | a function of an overlay named from main (or from another overlay), an unknown name, an address in an overlay window | **error**: the list on stderr, exit 1, nothing written |

The other errors (all exit 1 with every finding listed, nothing written): a function the source says is C but `libgame.a` does not define, one the
source says is `INCLUDE_ASM` that `libgame.a` does define, a name defined by both libgame and libpcrt, a game function that is still asm and whose name `libpcrt.a` defines (its stub would sit next to
the runtime's definition and the archive group would pick one by extraction order; the runtime does not override game functions anywhere, so
there is no "runtime wins" rule), two game functions of main at one PS1 address (the R4 table is keyed by address; no alias policy; `main.elf` has none today),
an HLE name that `libpcrt.a` does not define, an entry that is not a game function. An archive that does not match the sources (a member without a source file) is a setup error, exit 2: run `make pc`
first. Also an error is a reference from main to an overlay symbol (a name `<id>__NAME`): main reaches the overlays through addresses and the R4
tables only. The overlays themselves are in "Overlays" below.

**Library calls without an HLE: this replaces the study's error rule.** The study (E.2) made a `lib-nohle` symbol a generation-time error. That cannot
stand once every main game function is in the R4 table: every library call the *whole* game makes, not only the ones a rung enters, would need an HLE
before the program linked at all. A `lib-nohle` symbol gets a stub instead, and the stub **always aborts**, with `pc_missing_lib: <name> (0x<addr>,
a Psy-Q library function with no HLE)`, also under `MML_PC_MISSING=log`: a game stub may return 0 in survey mode (see below) because the next
function is the thing being measured, but a library function that does not exist cannot return a value some caller relies on (the libsnd calls
do, D9), so a survey run must not step over it. They are listed apart in `closure.json` (`stubs_lib`) and in the report. The rung report's
"without HLE" line is tasks 5 and 6's work list: the library names the rung enters.

**Link order and why.** [S] `pc_game` is linked as `pc_main.o`, then `--start-group libpcrt.a libgame.a libpcstubs.a --end-group`, then `syms.ld`,
`-T arena.ld`, `--gc-sections`, no SDL3 yet (task 11). `libpcstubs.a` holds only definitions of symbols the game objects leave undefined, so it
resolves them last: a stub never shadows a C definition (a name defined in both would be the error above). The group is needed because `libgame.a` calls
the HLE (`libpcrt.a`) and the HLE calls into the game's data and into the table. The other programs (`pc_selftest`, `pc_threadtest`, the check programs)
do not link `libpcstubs.a` or the table: `libpcrt.a` has the table's code (`r4.c`) but no table, which is what keeps their behaviour and tests unchanged
(next section).

**Survey mode.** `MML_PC_MISSING=log` makes `pc_missing_func` print its line once per function and return 0 instead of aborting. It is a measuring
tool (what comes after the first stop? how many distinct asm functions does a rung hit?), never part of a check: a function that returns 0 for a
function that should have done work breaks any contract the caller has, so the run says nothing about correctness. Other values of the variable are
an error (the abort names the accepted values). `make pc-game` forces `MML_PC_MISSING=abort` for its child, whatever the environment says.

**How to read a stop line.** `make pc-game` runs `build/pc/pc_game` (output in `build/pc/pc_game.log`) under a timeout and prints one line:

- `pc-game: stopped at pc_missing_func: func_80012938 (0x80012938, 80 bytes asm)`: the game reached an asm function. The lines under it in the log give the
  thread (the handle of the running coroutine, or "the scheduler/main thread") and the return addresses translated to names (best effort: the nearest game
  function at or below the address within 16 KiB; the stubs and the abort code live in the linker section `pc_missing` and their own frames are skipped, so the
  first name is the game function that entered the stub; an inlined function shows its caller; a sanitizer runtime frame may show as a bare address). **That function is the next to decompile**
  for the PC build to get further; `closure.py --report` says in which rung it was first entered.
- `pc-game: stopped at pc_missing_lib: __main (...)`: the game reached a library function with no HLE (tasks 5 and 6).
- `pc-game: exited with status 0`: the program ran to its end.
- `pc-game: FAIL (...)`: an exit by any other signal (a segfault, a sanitizer trap), a nonzero status, a hang past the timeout, or an abort that is
  not one of the two stop lines above (an R4 miss, a `ps1_fatal`: its own message is shown): a bug in the port, not progress. A stop line counts
  only as the *only* one in the log and the last thing but its own `thread:`/`from:` lines: another message after it (`ps1: ...`, an assertion), or a
  second stop line (a stub that returned), is a FAIL. A timeout, or SIGINT/SIGTERM/SIGHUP to the runner, stops the program's whole process group
  (SIGTERM, SIGKILL 2 s later, also when the leader already exited) and the runner exits 128+n.

[M] Today (`make pc-game`): `pc-game: stopped at pc_missing_func: func_8001B89C (0x8001B89C, 688 bytes asm)`. The boot rung and the title's 14 st01 functions run as C (the overlay lookup of "Overlays" serves them). The stop before it, `CloseTh` on the running thread (`func_80012ECC`, a task ending itself, called from the fade task `func_80017ED0`), is fixed in the kernel HLE ("Kernel and events"); the one before that was the HLE's stop for `ratan2(0, 0)`, which the original does not have: it returns 0 there ("libgte set-up and libsys").

**`closure.py --report [--log FILE]`.** [S] Per rung of the function-coverage JSON (default `build/pc/fncov/default.json`, from
`tools/pc/redux_fncov.py --json`): the main game functions the rung enters, how many are C (any tier; how many FUNCTIONAL), how many are stubs
and their bytes, the stubs by size (the largest `--limit`, all with `--names`), the overlay functions entered per overlay (C / stubs; see "Overlays"), the
library functions entered split with HLE / host libc / without HLE, and the names without. With `--log` (a `pc_game` log) the last line says where the
last run stopped and in which rung that function was first entered. The tiers come from the closure (current sources), the names from the JSON; it is a
pure function of the build tree and the JSON. `tools/next.py --rung NAME` ranks only the still-asm functions of a rung (`--fncov FILE` for another
JSON), which is how the decomp lane works the ladder.

[M] Today's totals (`closure.json`; the overlays' are in "Overlays"): 1,147 game functions of main, 402 C (156 FUNCTIONAL, 246 MATCHING) and 745 stubs, of which 64 are referenced by C code; 7 library stubs; the R4 table has 1,251 entries (402 C, 745 stubs, 104 HLE'd library functions) and 434 library names; the walk takes 429 sections of the 14 main members from 402 roots; the externals are 751 data, 7 lib-nohle, 3 libc, 106 runtime. The boot rung enters 85 game functions (all C), 63 library functions with HLE and none without; the title rung 235 (234 C, 1 stub of 688 bytes of asm) and 87 library functions with HLE, none without.

### R4 table

[S] `r4_main.c` defines `pc_r4_main`, a `Ps1FnTable`: a sorted array of `{u32 addr; void (*fn)(void);}` for every game function of main (the C
definition, or the stub when the function is still asm) and for every library function that has an HLE; the names in parallel (for messages); and a list
of the other library functions' addresses and names (so a miss can say "that is a library function without an HLE"). `src/pc/runtime/r4.c` holds the
code, `include/ps1ptr.h` the interface:

- `pc_ps1_fn(addr)` (what `PS1_FN` calls): a binary search; a hit returns the function. A miss aborts with the address and the nearest names below and
  above, "Psy-Q library function X, which has no HLE" for a library entry, or, for an address from `0x800D8800` (`PS1_OVL_WINDOW_FIRST`, the first
  overlay window) up, the overlay lookup of "Overlays" below.
- `pc_ps1_fn_addr(fn)` (`PS1_FN_ADDR(f)`: the reverse, for a native function pointer that C code must store as a PS1 address, e.g. a callback for
  `OpenEvent`): a linear scan by pointer; a miss aborts ("not in the table"). The scan is for rare calls; a call per frame would deserve a hash.
- `pc_r4_install(&pc_r4_main)` registers the table; `pc_game`'s `main` does it first.

**Why an installed pointer, not a weak symbol.** A table found by link order or by weak symbols works in whichever program happens to link the
generated file and silently does not in another; an explicit `install` is a line anyone can read, and the programs that do not call it (`pc_selftest` and the
rest) keep the old behaviour exactly: with no table, `pc_ps1_fn` aborts with `R4: no native function registered for PS1 address 0x...` whatever the
address, the message the selftest and the sanitizer controls check, and `pc_ps1_fn_addr` aborts with "no function table installed". Those checks still
mean what they did: no table is registered, so every address must fail.

**Not here yet.** Callers of `PS1_FN` that read the table before `pc_game` installs it (there are none: `main`
installs it before `pc_kernel_init`). The table is a plain array in `.rodata`: no relocations beyond the function pointers, nothing the loader writes.

### Overlays

[S] All 44 overlays are linked into `pc_game` (M7 task 14, D-M7 item 2); no code is loaded into a window. What exists:

- **Build** (`tools/pc/configure_pc.py`, `tools/pc/ovl_link.py`). `split_overlays` separates `src/ovl/<id>/...` from main's sources: main's go into
  `libgame.a`, each overlay is one object `build/pc/ovl/<id>.o`, in `libpcovl.a`. `ovl_link.py` runs `ld -r` over the overlay's objects, then
  `objcopy --redefine-syms` prefixes every global the objects define and every undefined reference to a function of the overlay's own ELF
  (`build/us/ovl/<id>.elf`: the function is still asm, and the closure's stub carries the prefixed name) as `<id>__NAME`. Every other undefined symbol
  (main's functions, the runtime, libc) and every overlay *data* symbol stays as it is. No source change, no `-D` renaming. A name that already
  carries the prefix, or an id that is not `stNN`/`shl_NN`/`support`, is exit 1.
- **Data** is in `ps1ram`, not in a native copy: `gen_syms.py --overlay-elf` (repeatable; the 44 overlay ELFs) adds the data symbols the main ELF does not have
  (`D_80100C88`, ...) to `syms.ld` by the same four rules, unprefixed. The 2,947 names defined by more than one overlay are all at one address each;
  a name at two addresses is an error. An overlay's data symbol is therefore the same name, at the same `ps1ram` offset, whichever overlay is loaded,
  as on the PS1.
- **The closure** (`closure.py`, `--ovl-elf-dir`, default `ovl/` next to `--elf`). Per overlay: every function of its ELF is a game function; one that the
  prefixed object defines is C and a root of the walk (with what it reaches), one it does not is a stub named by the prefixed symbol, whose message names the
  overlay (`pc_missing_func: st01:func_80100030 (0x80100030, N bytes asm)`). The stubs follow main's in `pc_missing_funcs`. A function whose source tier
  disagrees with the object (C in the source and not defined, or the reverse) is an error, as in main. A reference from main, or from another overlay,
  to `<id>__NAME` is an error; an overlay's reference to a function of main is main's own. Two overlays at one window with one id, or an id of 0, are errors.
  `r4_ovl.c` holds, per overlay, a `Ps1FnTable` of its functions at their window addresses (names `st01:func_80100030`) and `pc_r4_ovl`, the
  windows (`[base, next base)`, the last to the end of RAM) with their overlays and ids; `closure.json` has an `overlays` object (window, id, counts, one
  line per function). `--report` prints, per rung, the overlay functions entered per overlay as C / stubs (the coverage JSON holds bare names, and the
  windows overlap, so a name shared with another overlay is credited to every overlay of the rung that has it; a note says when the counts differ from the
  coverage run's).
- **Which overlay is loaded** is read at the call: the u32 at the window's first address in `ps1ram`. A stage or SHL chunk's payload starts with its id (a data
  word: 0x14 for st01, 0x13 for st00, 0x05.. for the SHL overlays; `include/memmap.h`, `PS1_STAGE_WINDOW`), SUPPORT's first word is an address inside its own
  window (it has no other occupant). `closure.py` takes each id from the first word of `build/us/ovl/<id>.bin` and checks that the ids of one window are
  distinct. Why this and not a loader-recorded id: the chunk loader copies the chunk verbatim, and the word is what the game itself and the Redux probes
  (`redux_ramhash`, `redux_fncov`) already read as "the window"; it identifies which chunk's bytes are resident, needs no second state to keep in step with the
  bytes. **What it does not do**: the first word is the only thing read, so it neither proves that a load has completed nor detects stale contents. A window
  still holding the previous chunk's id after an unload is indistinguishable from a loaded overlay, and a chunk whose first word has arrived but whose
  remaining bytes have not selects its native code at once. Window 0 (nothing ever loaded) and a word that is no overlay's id are the only states that abort.
  [A] The dispatch assumes the game calls into a window only after the load of the chunk there has completed, which is the game's own invariant on the PS1
  (the code it calls is those bytes); it is not checked here, and nothing in the tree supports a stronger statement. Stale or partial-load rejection would
  need the loader to register and invalidate windows (a lifecycle record kept in step with the loads); that is not implemented.
- **`pc_ps1_fn(addr)`** for an address from `PS1_OVL_WINDOW_FIRST` up, after the main table misses: no overlay tables installed (`pc_r4_install_overlays`
  not called), an address in none of the windows, a window whose first word is 0 ("nothing loaded"), a word that is no overlay's id (the message names the id), or an
  address that is not a function entry of the loaded overlay (names the overlay, the id, the nearest names) are aborts. `pc_ps1_fn_addr(fn)` also searches the
  overlays' tables: a prefixed definition is its overlay's own, so the pointer says which overlay it is, loaded or not. `pc_r4_name` and `pc_r4_host_name` know
  the overlay tables too. `pc_game` installs them after the main table; the programs that do not keep the old behaviour.
- **Tests**: `tests/test_ovl_link.py`, `tests/test_closure.py` (prefixing, tables, stubs, errors, report; the stub's stop line), `tests/test_configure_pc.py`,
  `tests/test_gen_syms.py`; the lookup itself in `pc_selftest` (`test_overlays`: a synthetic main table and two windows, two overlays sharing an address, no table / nothing
  loaded / unknown id / hit / not an entry / reverse / SUPPORT's address-valued id).

[M] Today (`closure.json`): 1,147 game functions of main, 402 C (156 FUNCTIONAL) and 745 stubs, 64 of them referenced by C code; 7 library stubs; the R4 table has 1,251
entries (402 C, 745 stubs, 104 HLE'd library functions) and 434 library names. The 44 overlays have 8,832 game functions: 1,061 C (5 FUNCTIONAL) and 7,771 stubs, 143 of them
referenced by C code (st01: 20 functions, 14 C and 6 stubs; the 14 the title rung enters are all C). The title rung enters 14 st01 functions, all C; the stage rung 45 of st00
(1 C, 44 stubs) and the same 14 of st01.

## pc_game start-up

What the PS1's BIOS and crt0 do before the game's first function, done by C in `src/pc/game/pc_main.c` (M7 task 10). The program is
`pc_game [--cue FILE] [--exe-sha1 HEX] [--frames N] [--ramhash FILE [--ramlines FILE] [--checkpoints N] [--margin N]]` (`--frames`: "Idle hook" below).

1. **The disc.** `--cue` (default `<repository root>/disks/us/MML.cue`, the root baked in at build time) is opened read-only through the CD
   layer; `CdInit`, then `pc_cd_iso_read_file` (`src/pc/cd/cd_iso.c`) finds `ROCK_NEO.EXE` through the ISO 9660 walk and reads it with the
   libcd HLE calls the game's own loader uses. `--exe-sha1` (the runner passes `config/disc.us.yaml`'s) is compared with the SHA-1 of what was
   read (`pc_sha1_hex_of`, our FIPS 180-4 code); a mismatch is a setup error. Without `--exe-sha1` the check is skipped (the hand-run case).
2. **The load.** `src/pc/cd/cd_exe.c` (`pc_exe_boot_load`): the PS-X EXE header is parsed (`pc_exe_parse`: magic, text address `+0x18`, size `+0x1C`,
   bss `+0x28/+0x2C`), the text is copied into `ps1ram` at the header's address and the bss range cleared. **The bss range**: from the header
   when it carries one (size nonzero), else from the linked bounds. ROCK_NEO's header has none (`+0x28/+0x2C` are zero: the PS1 clears the range
   in crt0's first loop, `__SN_ENTRY_POINT`, which this program never runs), so the bounds are the two addresses that loop loads, the symbols
   `D_80098158` and `D_800C5688` (`0x80098158-0x800C5688`) of the matching build's ELF, which `tools/pc/gen_syms.py` emits into `build/pc/syms.ld`
   as `pc_main_bss_start` / `pc_main_bss_end` (names and addresses only; a missing symbol pair emits nothing and `pc_game` then fails to link, a
   bad range is a generator error). They are not splat's `main_BSS_END` (`0x800D8800`): that ends the section as laid out and is `0x13178` bytes
   past what crt0 clears. `pc_exe_choose_bss` reports which source was used (`header` / `linked`); an end outside RAM or past the text is a setup error.
3. **The EXE-image check** (H.3, `pc_exe_verify`): after the load, every byte of the text range outside the bss range equals the file's own, and the
   bss range is zero; a mismatch is `ps1_fatal` (a bug in the loader or a stray write, never a data problem). It is part of start-up and covered by
   `pc_cdtest` (`src/pc/cdtest/exetest.c`: corrupting one byte inside and outside the bss range, at the range's edge, is caught with its address).
4. **The rest.** `pc_hooks_set_frame_limit` (with `--frames`), `pc_r4_install`, `pc_kernel_init`, `pc_clock_reset`, checkpoint 0 (with `--ramhash`), then `func_80011C90()`.

**Sharing with `make pc-cd`.** `pc_cdcheck` (`src/pc/cdcheck/`) now calls the same `pc_cd_iso_read_file`, `pc_sha1_hex_of` and `pc_exe_parse`
instead of its own copies; what stays in it are its checks (the LBA from `disc.xml`, the two symbols against bytes the wrapper derives, the negative
runs). `src/pc/runtime/outpath.c` (`pc_out_confine_dir`, `pc_out_join`, `pc_out_open`) is the output confinement `pc_xacheck` had, moved and given
the root as an argument: under `<root>/build`, plain directories, `O_NOFOLLOW`, one hard link; `pc_xacheck`, `pc_game --ramhash` and the tests use it.

**Exit status** (`tools/pc/game_run.py` classifies it; `make pc-game`): the program exits **2** with one `pc_game: setup error: ...` line for anything that
stops it starting (usage, no or unreadable disc image, a disc image too short for its volume descriptor, root directory or the EXE or an extent past its end (checked by `check_span` in `cd_iso.c` before each read, so it is a message and not the drive model's fatal), another EXE than `--exe-sha1`, a malformed EXE, an unusable `--ramhash` path (checked when it is opened: the name, the confinement, the result's `lstat`, the temporary file created and removed again), a failure writing checkpoint 0). A failure at a later checkpoint, or a read the drive model cannot deliver while the game runs, stays a runtime failure (an abort, `ps1: ...`): `game_run.py` prints
`pc-game: setup error: ...` and exits 2 (not a FAIL of the game). A runner with no image at all says `pc-game: skipped: the disc image ... does not exist`
and exits 2 before running anything. Exit 0 is a normal end (a `--ramhash` run that reached its stop rule); an abort whose only text is one
`pc_missing_*` stop line (and that stub's `thread:`/`from:` lines) is the expected stop; any other abort, signal, status or a hang past `--timeout` is
`pc-game: FAIL (...)`, exit 1.

**`PC_HOOK`.** `include/version.h`: on the PS1 `PC_HOOK(...)` is empty; under `VERSION_PC` `PC_HOOK(name, args...)` is `pc_hook_<name>(args)` (declared in
`include/pc_hooks.h`; the arguments are not evaluated on the PS1). The uses today are `PC_HOOK(checkpoint);` at the top of `Cd_request_finish` (`src/main/game_80017618.c`), after the
declarations (the compiler is C89), and `PC_HOOK(frame);` / `PC_HOOK(idle, Frame_vsync_count[0] < lim);` in `func_80011C90`'s frame loop (next section). `src/pc/runtime/hooks.c` defines `pc_hook_checkpoint()` (calls the handler `pc_hooks_set_checkpoint` installed, none
by default), so any program linking `libgame.a` resolves it. `make check` is byte-identical with the hook (the macro is empty there); that is the proof.

**`matrix_trans_zero`: measured** (M7 stage 6, task `mulwatch`; a one-off probe, not a repo tool). `PC_HOOK(matrix_trans_zero, &mul)` in st00 `func_80112D14` (`src/ovl/st00/text.c`) zeroes the three
translation words of the local `mul` that `MulMatrix0` leaves alone, so the copy to record+0x2C/0x30/0x34 stores a defined value on the PC (stack contents on the PS1). Question: does anything read those words?
Method: the boot smoke (`redux/boot_smoke.lua`, title, New Game menu, first stage, then 16,000 live frames with no input: 18,368 vsyncs from boot) in PCSX-Redux (`-interpreter`, BIOS SCPH-7001
(US), `Scph7001.bin`) with a passive Lua probe loaded through `MML_SMOKE_PROBE` (kept in the session scratchpad, not in the repository): an Exec breakpoint on `func_80112D14`'s entry (address from
`build/us/ovl/st00.elf`, counted only while the window word `0x80100000` is st00's `0x13`), and on each record seen (`a0`) one Read and one Write breakpoint over its bytes 0x2C..0x37; each access decoded
from the instruction at `pc` (load/store opcode and `rs + imm` inside the range), the last store to each word kept per record, the record's byte 9 (`f09`, what `func_80113010` dispatches on) read at each load. Controls:
Exec counts on the dispatcher `func_80113010` (4,731 entries, f09 0x00 x3,412, 0x01 x91, 0x02 x620, 0x03 x608) and the handlers; the stores of `func_80112D14` itself were seen 91 times per word, one per call.
Of the 4,781 watched accesses 3,005 had both `pc` and `pc - 4` as matching instructions (the later was taken); the 894 loads and 882 stores with only one candidate were all at `pc`, and the three load sites
below have equal counts, so the attribution holds. Result (a third run asked for 40,000 live frames died part-way with a Redux `Lua Breakpoint invoker threw an exception`, no final dump, its last interim dump has the same counts; the 12,000 and 16,000-frame runs finished clean, `end errors=0`): `func_80112D14` ran 91 times on 2 distinct records (vsyncs 6,167..6,345, 90 of them on one record), and the words were loaded from **three sites only, all in main's `func_8002A160`** (`+0x178`, `+0x17c`, `+0x180`: `lw` of block+0x18/0x1C/0x20 = record+0x2C/0x30/0x34, a 16-byte block copy
into the stack local at `sp+0x38..0x47`), once per word per drawn frame:

| site (per word) | loads | value read |
|---|---|---|
| `func_8002A160+0x178/0x17c/0x180` | 90 per word, record f09 = 1 | last store `func_80112D14+0xb8/0xc4/0xd0`: the `MulMatrix0` translation words (stack contents on the PS1) |
| same | 620 per word, record f09 = 2 | the same stores (`func_80112E80` and the library's `MulMatrix0` write none of the three words) |
| same | 184 per word, record f09 = 3 | last store `func_80112F70+0x40/0x44/0x48`: another writer's value |

No load from any other pc (no st00 handler, no `StgMove` reader, no library code, not `func_80112D14` itself), none of a value no one had stored. Static check of `func_8002A160`'s asm: `sp+0x3C/0x40/0x44` are only
stored (the copy), never loaded, and no pointer into that range is formed (the `sp`-based pointers are at 0x10, 0x20, 0x28, 0x2A, 0x2C with reads to 0x39, and 0x48/0x50), so the loaded words are dead; the C
`func_8002A160` (what the PC runs) has no such copy. Verdict: the hook's assumption holds in the form "no consumer depends on the words" (the earlier static survey missed the load, a dead block copy); the
comment in `text.c` ("Nothing reads them") is not literally true on the PS1 and should say that. Limits: one autonomous run of the first stage's opening, two records; a Read breakpoint matches an access
by its first address.

**Idle hook and frame bound** (M7 task 12). `func_80011C90`'s frame loop (`src/main/game.c`) starts every pass by waiting until the VSync callback has raised
`Frame_vsync_count` to `scratchpad[1]` (2 at boot: one pass per two vblanks): `do { PC_HOOK(idle, Frame_vsync_count[0] < lim); } while (Frame_vsync_count[0] < lim);`. Nothing in that loop is a
library call, so without the hook the wait reads the same word forever (`make pc-game` was `FAIL (no exit within 20 s: hang)`).
- **The callback** that raises the counter is `func_800123FC` (installed by `VSyncCallback` in `func_80011F04`, and again by the scheduler's restart path in
  `func_80012C80`): it *adds* 1 to `Frame_vsync_count` and returns it (the design report's D.2 said "decremented"; the C and the PS1 asm say adds, and the loop
  compares with `<`). The libetc HLE hands it to the clock (`pc_clock_set_vblank_fn`), which calls it at each vblank after the counter and the pad refresh.
- **`pc_hook_idle(waiting)`** (`src/pc/runtime/hooks.c`, no handler to install) is `if (waiting) pc_clock_advance(pc_clock_ticks_to_vblank())`, `waiting` being the loop's own
  condition, passed as the hook's argument (the smallest form: the loop stays the `do`/`while` with an empty body on the PS1, whose object is unchanged, and the argument is
  not evaluated there because `PC_HOOK(...)` is empty). One call with the wait open is exactly one vblank, from any
  position inside a vblank span (150 ticks); a boundary already due (time moved behind the clock's back) is the one it handles, with no time moved. The vblank's
  CD events due up to it are delivered first, as in the CD layer's own waits. A wait that is already satisfied (the counter at or above `lim`, or `lim` 0) spends no time and runs no callback, as the PS1's empty loop leaves at once. No wall-clock sleep and no SDL (presentation is task 16). With vblank handling off
  (`StopCallback`) the time still reaches the boundary but no callback runs, so a wait on the callback's counter would not end: loud only by the runner's timeout.
- **`PC_HOOK(frame)`** is the first statement of each pass; `pc_hooks_frames_completed()` is the number of calls minus one (the first call starts pass 0). `--frames N`
  (N from 1 to 2^31-1, digits only: `pc_hooks_parse_frames`; anything else is a setup error, exit 2) ends the program with `pc_game: frames N reached` and exit 0 at
  the call that finds N passes completed, so N whole passes ran, the work after the wait included. Counting at the top, not inside the idle hook, because a pass whose
  wait is already satisfied advances no time in the idle hook. `tools/pc/game_run.py` passes `--frames 600` by default (`--frames N`, `--frames 0` for none; an own `--frames`
  after `--` wins), so `make pc-game` ends by itself: `pc-game: exited with status 0 (pc_game: frames 600 reached)`. A `pc_missing_*` stop before that is the same stop as before.
- **Busy waits.** The scan of the C sources and of every still-asm function of main (a label, up to five instructions of loads and ALU work without a call or a store, a
  branch back to it) finds this one spin only (the other hits are loops over a finite range or list); LOGO's `while (D_80059C2C != 0)` is not in `pc_game`. The other waits of
  the boot rung are library calls and the kernel yield: `CdSync` and `VSync` move the clock (the CD layer's waits), but `DrawSync` returns synchronously without moving time (the
  software GPU is not asynchronous), and `ChangeTh` switches coroutines without advancing the clock itself; a task that yields returns control to the frame loop, whose idle hook
  then spends the time. `make pc-game` currently stops earlier, at an address-translation abort from `D_800AD15C` (`s32 *D_800AD15C[]` in `src/main/game_80017618.c` holds a
  host pointer that `func_8001AEF0` reads back as a PS1 address; a decomp-lane fix, not an idle-hook matter).
- **Test**: `pc_padtest` (it owns the clock): one idle call is one vblank at six offsets in a span, the callback runs once per call and sees the raised counter, a due boundary,
  vblank handling off, the game's wait with `lim` 1..3 ends after exactly `lim` calls, a wait already satisfied (count equal to or above `lim`, `lim` 0, three offsets in a span) spends no time and runs no callback, the frame bound (the call, once; the count; a bound of 1; no bound), `--frames` parsing.

**`--ramhash FILE`** writes the PC side of "Boot-rung RAM comparison": checkpoint 0 at `main` entry, then one per `Cd_request_finish`, the same stop
rule as `redux_ramhash.py` (`--checkpoints N`: 0..N; else the first checkpoint whose word at `PS1_STAGE_WINDOW` (`0x80100000`) is `0x14`, plus
`--margin`, default 1; the program then exits 0). `src/pc/runtime/ramhash.c`: 512 page hashes of `ps1ram`, FNV-1a 32 over little-endian words (the
Python definition's text is compared by the tests), `frame` the virtual clock's vblank count, `state` the fixed value `"PC"` (the comparer does not read
it), `window` and `stage` from `ps1ram` and `Game_stage`. The JSON is written to a uniquely named, exclusively created temporary (`.pcout-XXXXXX` in `FILE`'s directory, `outpath.c`'s `pc_out_tmp_create`, the same calls as the frame dumps; nothing is ever made at `FILE.tmp`, and an existing file of that name is not looked at), `fsync`'d and renamed over `FILE` after every checkpoint (the directory and `FILE` are looked at again before the temporary is made and just before the rename: a link or another file put there since the start is refused), so
a run that aborts later leaves a valid file of the checkpoints it reached (`pc.complete` is false until the stop rule is met; `pc.exe_sha1` and the
selection are recorded). `FILE` must lie under `build/` (the confinement above).
`--ramlines FILE2` (needs `--ramhash`, opened together with it before checkpoint 0, the same confinement; the results `FILE`/`FILE2` must differ, as written and behind the directory's real path: compared before any file is created or removed, so `--ramhash X --ramlines X` is exit 2 with an existing result left intact (`--ramhash X --ramlines X.tmp` is two ordinary names now: the temporaries are not named after the results); a result name starting with `.pcout-` is refused; the same rule covers `--dump-frame` destinations: the one or two result names are compared with every dump destination before this writer or the frame dumps open anything, "Video") is the line mode: at every checkpoint the same
hash of every 64-byte line (64 per page, 32,768 per checkpoint; `pc_ramhash_line`), written the same way (temporary file, `fsync`, rename) as `FILE2`
(schema 1, `kind: "lines"`, `side: "pc"`, `checkpoints[].pages`: 512 strings of 64 x 8 hex digits, about 2 MB per checkpoint). Cost: about 0.3 s for the PC run.

**`make pc-ramhash`** (`tools/pc/ramhash_run.py`): runs `pc_game --ramhash build/pc/ramhash/pc.json` through `game_run.py` (log `build/pc/ramhash/pc_game.log`,
a stale `pc.json` removed first), then `ramhash_compare.py build/pc/ramhash/redux.json build/pc/ramhash/pc.json --common` (the new option cuts both files
to the checkpoints both have). With `redux.lines.json` next to `redux.json` (`redux_ramhash.py` writes it unless `--no-lines`) it also passes
`--ramlines build/pc/ramhash/pc.lines.json` and the comparer `--lines-redux/--lines-pc` and `--report build/pc/ramhash/lines.txt` (every differing page narrowed to
its differing lines, see "Line narrowing" below); without it a note says pages only. Stale `pc.json`, `pc.lines.json` and `lines.txt` are removed first.
 Exit **0**: the run ended normally (a stop line or exit 0) and every checkpoint both sides reached matches; the last line
says `PASS (K of N checkpoints compared, all match)` and the line before it how far the PC got and how it ended. **1**: a compared checkpoint differs, or the
PC run failed (not a stub: another abort, a signal, a hang past the timeout), or it wrote no checkpoint. **2**: setup (no program, no image, no `redux.json`:
the message names `tools/pc/redux_ramhash.py`; a bad output path; the program's own setup error). An early `pc_missing_*` stop is not a failure by itself.

**Checkpoint 0 against Redux** [M] (the run now ends at `ps1: ps1_to_host: address 0x005c91f8 is not in PS1 RAM` in `func_8001AEF0`, in pass 0 of the frame loop, before any `Cd_request_finish`: `D_800AD15C` holds a truncated host pointer (pointer-bearing extern, task 7); the PC reaches 1 of 6 checkpoints). 296 of 512 pages are compared (excluded:
kernel 16, stack 16, window leftovers 184: the window rule). **Two pages differ**, both understood, neither a bug of the PC:
- `0x80098000-0x80098FFF`: exactly **one word**, `0x80098730`, Redux holds `0xBFC03D60` (a BIOS address), the PC holds zero. It is the `ra` that crt0's startup
  stores for its later return (`sw ra, ...` into `D_...8730` before `InitHeap`, in `psyq_crt0.s`); the PC does not run crt0 and the value is the BIOS's.
  Everything else of the page, the whole crt0-cleared range (`0x80098158-0x800C5688`, one nonzero word at checkpoint 0: this one) and the `.data` before it, is equal.
- `0x800F0000-0x800F0FFF` (one 4 KiB page; the difference is in its first 2 KiB): Redux holds **2,048 bytes** (one CD sector's worth; 511 of the page's first 512
  words nonzero, the rest zero), the PC zero. The page has the same hash at all six of Redux's checkpoints. That shows it is **stable at those six moments**, not that
  nothing writes it (a write in between, or one that restores the same bytes, would not show). The plausible diagnosis is residue of the previous program (LOGO,
  `LoadExec`'s loader; `include/memmap.h` names `0x800F0000` as LOGO's sector buffer), outside the EXE image and the stage window. It is a diagnosis, not a
  measurement: what would establish it is write tracing (a Redux write breakpoint on the range from reset to checkpoint 0 and on, naming the writer) or a
  provenance check (LOGO's own run writing the sector there), and whether a later game or chunk load owns the range.
Not excluded yet (`config/pc_ram_excluded.yaml` is the user's acknowledgement and is not edited here). For `0x80098730` the review's recommendation is a
**four-byte comparison exclusion** (class `kernel`, the BIOS return address crt0 saves) once the comparison goes below page granularity (the 64-byte/word
narrowing step); a page-level entry would hide the `.data`/`.bss` boundary page's real content. The alternative is an explicit, documented start-up contract in
which the PC writes the pinned BIOS return address itself (`0xBFC03D60`: no `.text` entry of OpenBIOS's `openbios.map` covers it, so it is most likely the retail BIOS's); that value is an oracle-specific compatibility constant (neither a host pointer nor derivable from
the EXE header), so it is only acceptable as that documented contract, **never as a measured constant inserted to make the comparison MATCH**. For
`0x800F0000-0x800F0FFF` choose the exclusion only after its producer is established (above): fixed, or conditional on the range not yet being owned by a
load; a precise class (`loader-leftover`) says more than `host-value`, and no copied game or RAM bytes may reproduce the residue.
Until then `make pc-ramhash` reports these two pages as the difference (now narrowed to 33 lines: `0x80098700-0x8009873F` (1 line) and `0x800F0000-0x800F07FF` (32 lines)).
**Evidence for `0x800F0000`** [M] (ramline r1: a Redux write breakpoint over `0x800F0000-0x800F07FF` and Write breakpoints on the DMA channel base registers, reset to checkpoint 5;
single values only): the producer is **CD DMA (channel 3) pointed at `0x800F0000`, 954 times between frames 722 and 1170, issued from `pc=0x800151CC`**, code that exists at that address only
while LOGO.EXE runs (ROCK_NEO.EXE loads over it later); the breakpoint also saw 1,978 CPU stores into the range, the last from `pc=0x80015214` (next to the DMA issuer; the first from
`pc=0x801C0D88`, not looked at further), and the line hashes equal checkpoint 0's at all six checkpoints. So the producer is LOGO's sector reader and the range is its buffer left over
by `LoadExec`, which the PC never runs; that a later store restoring equal bytes is excluded is not shown. **Proposed exclusions (not added; the user decides)**: (1) `lo: 0x80098730, hi: 0x80098733, class: kernel, reason:
"crt0 stores the BIOS-supplied return address here before main (Redux 0xBFC03D60); the PC has no BIOS caller"`: needs word-granular exclusions in the comparer (it takes page ranges only today; the line
files make a 64-byte granularity possible, a word one needs the words); (2) `lo: 0x800F0000, hi: 0x800F07FF, class: loader-leftover` (a new class), `reason: "LOGO.EXE's CD sector buffer: CD DMA 3
into it 954 times before LoadExec, unchanged to checkpoint 5; the PC boots ROCK_NEO.EXE directly"`, conditional on nothing else owning it (a write after `main` to the range would be hidden:
the comparer would keep the page range `0x800F0800-0x800F0FFF`, which matches today). The same class would cover the 13 window ranges of LOGO's STR buffers at checkpoints 4 and 5 (5,122 lines,
`0x80108000-0x8018AFFF` in 13 pieces: `redux.lines.json` against checkpoint 0 gives them: every line equal to Redux's own checkpoint-0 line while the PC's is zero).

## Video

The first picture of the port (M7 task 16): `pc_game` can show the display area of the software GPU's VRAM in an SDL3 window and write it as
PNG files. Both are opt-in; a plain `pc_game`, `make pc-game` and every automated step stay headless (no SDL video device needed: SDL's video
subsystem is not initialised unless `--window` is given, and `pc_game` runs with `SDL_VIDEO_DRIVER` and `DISPLAY` unset, as before).

**Sources.** `src/pc/gpu/display.{c,h}` (the display area and its conversion to 8-bit RGB), `png.{c,h}` and `framedump.{c,h}` (our PNG writer and
the confined file output) are in `libpcrt.a`, no SDL3. `src/pc/sdl/video.{c,h}` (the window, the texture, the event pump) is in `libpcsdl.a`; its header
has no SDL type. `src/pc/game/frontend.{c,h}` connects them to `pc_game`. `pc_game` now links `libpcsdl.a` and the static SDL3 (the pad input rides
the same event pump), so `make pc-game` needs the SDL3 build (`make tools` first, minutes the first time).

**What is shown.** The display area as the game last set it (`gpu_soft_display()`: GP1(05h) start x/y, GP1(08h) mode), re-read at every vblank:
width 256/320/512/640 from mode bits 0-1, 368 when bit 6 is set, height 240 (480 only when bit 2, 480 lines, and bit 5, interlace, are both set: `(mode & 0x24) == 0x24`); 15-bit pixels expand each 5-bit channel `c` to
`(c << 3) | (c >> 2)` (31 -> 255, mask bit ignored); 24-bit mode (bit 4) is handled (bytes R, G, B in memory order from the row's first halfword,
`w * 3 / 2` halfwords per row; hand-derived in `pc_videotest`) though the game has not been seen to set it; the area wraps at the VRAM edges as the
hardware's counters do; GP1(03h) (display off) is a black picture. [A] The size comes from the mode bits only, not from the ranges GP1(06h)/(07h):
the game's `PutDispEnv` sets both from one rectangle, so they agree for it; a game that narrows the range for overscan would show more than a TV
does. Interlaced 480-line modes show the whole 480-row frame (VRAM is 512 rows), not one field.

**The hook.** The picture is taken from a vblank observer of the virtual clock (`pc_clock_set_vblank_observer`, `src/pc/runtime/clock.h`, step 4):
called once for every counted vblank, in order, right after the counter and the pad refresh and before that vblank's VSyncCallback function. The
game's own code is not involved (no new `PC_HOOK` site). The window and the dumps are therefore per vblank (60 a second of model time), not per
game frame; the game's frame loop spends 2 vblanks per pass here (600 passes = 1,207 vblanks). `--dump-frame N` counts vblanks of the clock
(`pc_clock_vblanks()`, the counter `Frame_vsync_count` accumulates from), not passes of the loop. Installing either option also installs the software GPU
as the `DrawOTag` sink (`gpu_soft_reset()`, `gpu_soft_install()`): `pc_game` did not do that before, so VRAM stayed empty; a plain run still does not
(it draws nowhere, as before, and its RAM comparison is unaffected: VRAM is not in `ps1ram`).

**Options** (also in `pc_main.c`'s header):

| Option | Effect |
|---|---|
| `--window` | opens the window (resizable, first size `--scale` x 320x240, default 2; the picture letterboxed, nearest-neighbour scaling, so aspect and integer scaling are left to SDL's logical presentation), presents once per vblank, **paced to 60 presents a second** (it is a real-time view: the boot's CD time is paced too, so the first seconds are slow; a run that falls behind does not catch up in a burst). The keyboard and gamepads reach port 1 through `pad_sdl` (mapping in `pad_sdl.h`). Closing the window, SDL's quit event (also SIGINT/SIGTERM) or Escape ends the run: `pc_game: window closed`, exit 0. No device: `pc_game: setup error: the picture: --window: SDL_Init: ...`, exit 2. |
| `--scale N` | the window's first size, 1..8; needs `--window` |
| `--dump-frame N FILE` | repeatable (up to 64): the display area as it is at vblank N (N >= 1) written as an 8-bit RGB PNG (our writer: stored deflate, CRC-32, Adler-32; no new third-party code; big files, 230 KB for 320x240), prints `pc_game: dumped vblank N (WxH) to PATH`. Headless or with `--window`. FILE is absolute or relative to the repository root and must resolve under `<root>/build` (`src/pc/runtime/outpath.h`: no symbolic link in the path or as the file; the destination must be absent or a plain file with **one** hard link). Every destination is normalised and checked first, with nothing created, opened, truncated or removed; two dumps with the same normalised path are refused (the later one is named); a file name starting with `.pcout-` is refused; only then is each directory tried with a file made and removed again, so a bad path is exit 2 before the game starts (`pc_game: setup error: the picture: --dump-frame N: ...`). Every refusal message of the output paths (`outpath.c`, `framedump.c`, `ramhash.c`, `frontend.c`) says its reason first and ends with the path (an errno text sits before the path too), so a buffer that cuts a very long path short never cuts the reason (`tests/test_pc_ramhash.py`, `test_a_long_destination_keeps_the_reason_of_its_refusal`: absolute paths of 200, 254 and 290 characters). A dump goes to a uniquely named, exclusively created temporary (`.pcout-XXXXXX`, `mkstemp`, in the destination's directory, so no requested destination, existing file or link can be one), is fsync'd, and renamed over the destination; before the temporary is made and again just before the rename the destination must still be the same file (device and inode; absent stays absent) with one link, so a link or file put there after the start is refused (`pc_game: ... changed since the start of the run`, the run stops) and the destination is left as it was. FILE.tmp is therefore an ordinary destination of its own and is never touched by a dump of FILE. **With `--ramhash`/`--ramlines` the outputs of the run are validated together**: `pc_game` resolves the RAM writer's names first (`pc_ramhash_names`: the page result, and the lines result when `--ramlines` is given, each as written and behind the directory's real path), then looks at every dump destination against them and against each other (`pc_frontend_check`, nothing created, opened, truncated or removed), and only then opens the RAM writer and the frontend. A dump that is either of those names, in either option order and under any spelling (`dir/./X`, `dir/../dir/X`), is `pc_game: setup error: the picture: --dump-frame N: ... is one of the files the RAM hash output writes` with exit 2 and every file that was there unchanged; the lines name counts only when `--ramlines` is given. A dump the run ended before (`--frames`) is `pc_game: --dump-frame N: the run ended at vblank M` and exit 1. A stop at a `pc_missing_*` stub before it is that stop. |

`tools/pc/game_run.py` passes the options on: `--dump N [N ...]` is `--dump-frame N build/pc/frames/vblank<N>.png` for each N, `--dump-frame N FILE` goes
through; `make pc-game DUMP="300 600"` is the first. It prints `pc-game: dumps: written 300, 600` (and `not reached ...`). It never passes `--window`
(`pc_game --window` is run by hand; no automated step opens a window). The PNGs are game output: they stay under `build/` and are never committed.

**Test.** `pc_videotest` (`src/pc/videotest/`, in `make pc-test` and `make pc-san-test`; `tests/test_pc_video.py` is its Python half): the CRC-32 and Adler-32
check values; the RGB conversion on a synthetic VRAM (every hand-derived pixel, the expansion, the wrap in x and y, the 24-bit packing, a blank
display, a buffer one byte short); the display area as GP1(05h)/(08h)/(03h) set it (every width, 480 lines, 24-bit, the largest start); the PNG writer
and the confined output (files written under `build/pc/videotest-work/`, decoded with `zlib` only by the Python test against the same pixel formulas,
including a 240,200-byte image of four stored blocks; the refusals: outside `build/`, `..`, a symbolic link as directory or file, a hard-linked
final file, a directory as the file; destinations named like the old fixed temporary in both orders (each its own file), duplicates under two spellings, the reserved prefix, an existing `FILE.tmp` kept through a failed and a good setup, a destination turned into a hard link, a symbolic link or a new file after start-up; a dump equal to each of the RAM writer's result names (as written and as `dir/../dir/./X`, either position among two dumps; an existing file kept, nothing created; the lines names only when the lines file is part of the run; `tests/test_pc_ramhash.py` runs the same on `pc_game`, with a combined `--ramhash`/`--ramlines`/`--dump-frame` run that writes all its outputs); the four bit-2/bit-5 combinations of the display height); then the window on SDL's dummy video driver, with a conflicting `SDL_VIDEO_DRIVER`/`SDL_VIDEODRIVER`/`SDL_RENDER_DRIVER` in the environment and no `DISPLAY` (every open sets the hints with `SDL_HINT_OVERRIDE`, fails before creating a window if one is refused or does not read back, and checks `SDL_GetCurrentVideoDriver()` is `dummy`; a real window is never opened in a test) (open, present, the picture kept, a size change, quit by event and by
Escape, a key reaching the pad core, the pacing lower bound, the refusals). `pc_padtest` also checks the clock observer (once per counted vblank,
in order, before the callback, not while vblank handling is off, nested vblanks included, kept across `pc_clock_reset`).

**What it shows today (2026-10-03, `make pc-game DUMP=...`, `--frames 6000`; `pc_game` then stops at `pc_missing_func: func_80014394`).** Vblank 100 and 300:
black, 256x240 (the boot's CD loads; the game has not set a display yet). Vblank 450: 320x240, the title demo's sky and sea, dark (fading in), a small
airship at the right edge. 600: the same, brighter, the first line of the opening text ("In a world covered by endless") rising from the bottom. 1000 to 4000: the
opening text scrolling by line (white, anti-aliased, over the sea and clouds, readable: "...Mother Lode...", "...Diggers..."), the airship drifting across.
6000: "Duty... Power... Who can say what truly motivates the Diggers?", a sea marker tower rising from the water. So textured, semi-transparent and
shaded primitives and the sky background render; no garbage and no gap is visible. The PRESS START screen and the New Game menu are later than the point
where `pc_game` stops (the Redux boot smoke's title is at its frame 1805, `make smoke`'s first-stage screenshots show the player in a dark room); the
pixel comparison with Redux at one game frame is task 17, not this one.

## Boot-rung RAM comparison

The equivalence test of the boot rung (D4', D-M7 in `docs/PLAN.md`; M7 study section H): the PC's 2 MiB of `ps1ram` at fixed moments
of the boot against Redux's at the same moments, page by page, exact inside a mask list. This section is the Redux side and the
comparer; the PC side (`PC_HOOK` in `Cd_request_finish`, `pc_game --ramhash FILE`) comes with the PC entry (M7 task 8). Tags: **[M]**
measured by the committed command. Hashes, addresses and counts only; a RAM dump never leaves Redux.

**Moments.** Checkpoint 0 is the first entry of `main` (`func_80011C90`, the first game function; the ELF has no symbol `main`) while gp is
ROCK_NEO's (LOGO.EXE has its own gp and code at the same addresses). Checkpoints 1..N are the entries of `Cd_request_finish` (a C function,
`src/main/game_80017618.c`: the CD request's completion), numbered from the program's start. The default run stops at the first one whose
word at `0x80100000` (the overlay window) is `0x14`, "title loaded", plus one more (`--margin 1`: the request that follows, so the
comparison also shows the PC does not diverge right after the overlay lands); `--checkpoints N` takes 0..N instead. [M] The default run
has six: frames 1366 (`main`), 1549, 1605, 1783, 1869 (the title chunk is in, `Game_stage` 1) and 1891. They are the frames of the study's
H.1 measurement, to the frame.

**The hash.** Per 4 KiB page of the 2 MiB (512 pages from `0x80000000`), 32-bit FNV-1a over the page's 32-bit little-endian words:
`h = 0x811C9DC5; h = ((h ^ w) * 0x01000193) mod 2^32`. In LuaJIT numbers are doubles, so the product is computed as
`x * 403 + (x << 24)` (`0x01000193 = 2^24 + 403`); a plain `x * 16777619` loses low bits (`tests/test_redux_ramhash.py` shows it).
`redux/ramhash_fnv.lua` is that implementation, `fnv1a_words` in `tools/pc/redux_ramhash.py` the Python reference, and the test runs the
Lua file under libluajit (the library Redux's Lua is) against the reference on synthetic pages. The PC side will use the same
definition; the JSON carries it as text and the comparer refuses a file with another.

**Determinism** [M]. Redux (BIOS not recorded, probably SCPH-7001) is deterministic at these moments, stacks and all: two boots give the same hashes for all 512
pages at all six checkpoints, and the same frames. `redux_ramhash.py` runs the boot twice by default and fails (`ramhash: FAIL (run 1
and run 2 differ at checkpoint N ...)`, naming the pages) if they do not: the comparison's premise. Cost ~1 min per run.

**A known word-level difference: `D_80098678[3]`** (4 bytes at `0x80098684`). The scene camera step `func_80038894` (`src/main/game_80037534.c`)
aims the camera through `func_80037FB4`, which copies four words of its vector argument into `D_80098678[0..3]`. On the fade path the caller
builds the vector on its stack and writes three words; the PS1 leaves the fourth unwritten, so `D_80098678[3]` receives whatever that stack word
held, while the PC's C writes 0 there (`vec[3] = 0`, a four-word local: an out-of-bounds read is not an option). If the comparison shows this
word differing, establish its last writer first (a write watchpoint on the word in Redux, or the PC's own trace): only a difference whose last
write came from the fade path's call can be this stack padding; a difference from any other writer is not explained by it and is a bug to chase. The
rule: no page is excluded for it; an exception, if one is ever needed, is one word defined by its last writer (a difference counts only when the
last write to the word came from the fade path's call), and the non-fade call of
`func_80037FB4` (its vector is the camera block's own words at +0x48, all written) keeps the word compared.

**What RAM looks like** [M] (`redux_ramhash.py` default; "EXE image" = ROCK_NEO.EXE's payload at its load address, zero elsewhere):

| checkpoint | frame | window word | pages equal to the EXE image / zero / other |
|---|---|---|---|
| 0 `main` | 1366 | `0x80010160` (LOGO's leftover) | 137 / 254 / 121 |
| 1 | 1549 | same | 133 / 222 / 157 |
| 2 | 1605 | same | 133 / 191 / 188 |
| 3 | 1783 | same | 133 / 189 / 190 |
| 4 title loaded | 1869 | `0x14` | 133 / 186 / 193 |
| 5 margin | 1891 | `0x14` | 133 / 184 / 195 |

At `main` the 121 "other" pages are the kernel area (`0x80000000-0x8000FFFF`: 0x80000000-0x80009FFF, 0x8000B000, 0x8000D000-0x8000EFFF),
the `.data`/`.bss` boundary page `0x80098000`, LOGO's leftovers in the stage window, and the top stack page. Pages change between checkpoints:
44 from 0 to 1 (kernel area, `0x80090000-0x800AD000`, `0x800B5000-0x800BCFFF`, the mode-0 primitive-buffer bases `0x801B8000` and `0x801D8000`, the stack),
24 to 58 at each later one; the title overlay lands between 3 and 4 (`0x80100000-0x80101FFF`, `0x8015B000-0x80161FFF`, MDT at
`0x80164000-0x80167FFF`).

**What is compared and what is not.** Compared: the EXE image (text and data), the bss, main's data areas written by loaded chunks and
by game code, and the stage window as loaded. Not compared, as ranges with a reason in `config/pc_ram_excluded.yaml` (its header
documents the format; a malformed entry is exit 2): the **kernel area** `0x80000000-0x8000FFFF` (BIOS tables; the HLE keeps its own
kernel block), the **stack region** `0x801F0000-0x801FFFFF` (native coroutine stacks differ). The study's other classes have no entry
yet: the **sound staging** class exists in the format but is empty (the two pages that change at the first CD request, `0x801B8000` and
`0x801D8000`, are the mode-0 primitive-buffer bases of "Game ordering tables and primitive buffers", so a missing write there is a graphics
bug until a sound writer is identified with its span and shown to be omitted by the approved stubs); the seven pointer externs (F) and the
kernel TCB records are single words inside pages the game writes with ordinary data, so they are masked per word once the 64-byte
narrowing exists, and **host-value** pages are listed only with evidence. A **rule in code** (`ramhash_compare.py`, `window_pages`; H.2
item 4): the stage overlay window `0x80100000-0x801B7FFF` is not compared while neither side's window word is a loaded chunk's id
(`0x14`, `0x13`), because before that Redux holds LOGO's stale bytes and the PC zero (the two words themselves may then differ: residue
versus zero). As soon as either side's word is a loaded id, both must hold that same id, and then **every** window page is compared,
including the pages the chunk does not cover: they are Redux's LOGO leftovers and show as differences (about 79 of 184 pages at the
title checkpoint [M]) until the PC reproduces them or the 64-byte/known-range step excludes them on independently established ranges.
An exclusion inferred from "Redux's hash did not change since checkpoint 0" is wrong (a chunk may restore the same bytes, and a PC that
misses that copy would match), so there is none. A page a chunk covers only in part also shows as a difference: the narrowing step's job.

**Commands.**
- `.venv/bin/python tools/pc/redux_ramhash.py` writes `build/pc/ramhash/redux.json` (and `run<k>.log`, the raw hashes), prints a
  line per checkpoint and ends `ramhash: PASS (checkpoints 6, pages 512, run-to-run identical)`. Needs `make`, `make disc`, `make redux`.
  Options `--runs`, `--checkpoints`, `--margin`, `--frames` (default 450: fewer leave the stage fading in and the smoke fails on a uniform
  screenshot), `--timeout`, `--out`, `--exe`, `--cue`, `--elf`, `--redux`, `--log`, `--no-lines` (below). It also writes `build/pc/ramhash/redux.lines.json`
  and `run<k>.lines.log` unless `--no-lines`. **Results are published all or nothing** (`redux_libcd.publish_output_file`, shared with the other tools: the destination
  must be missing or a plain file with one hard link and not a symlink, else exit 2 before any Redux process starts; the text goes to a fresh temporary file in the same
  directory, is fsync'd and renamed over the destination, so an interrupted or failed write leaves the previous file or none, never a partial one). A run removes the
  old `redux.json` and `redux.lines.json` **before** measuring, so a run that fails anywhere (smoke, log checks, run-to-run difference, publication) leaves no earlier result for
  `make pc-ramhash` to pick up; the lines file is published first and the page file last (a failure of either removes both), so a mixed pair never exists.
- `.venv/bin/python tools/pc/ramhash_compare.py REDUX.json PC.json [--excluded FILE]` applies the exclusions and prints, per checkpoint,
  `MATCH (N pages compared, M excluded: class count, ...)` or `DIFF <page ranges> (N pages of C compared; ...)`; last line
  `ramhash-compare: N checkpoints, M match, K differ`; exit 0 / 1 / 2. `--common` cuts both files to the checkpoints both have first (the summary line then ends
  `(common 0..C; first file has A, second B)`; `make pc-ramhash` uses it, since the PC run stops early). Each file must start at checkpoint 0 (kind `main`) and continue
  with contiguous `cd_finish` checkpoints 1, 2, ... (a truncated or misnumbered file is exit 2). Checkpoints are matched by number;
  kind and `Game_stage` must agree, and so must the window word unless both sides are unloaded (they say the two sides are at the same
  moment), the frame is not compared (the PC's is the virtual clock's).
  `--lines-redux FILE --lines-pc FILE` (the two line files; `--elf`, `--ovl-dir` for the names, `--max-ranges N`, default 24, `--report FILE` under `build/`
  with every range and every overlapping symbol name, published through the same all-or-nothing writer; a hard-linked or symlinked `--report` is exit 2 before anything is
  compared) narrow each DIFF to its differing 64-byte lines, see "Line narrowing" below. Each line file must hold **exactly** the checkpoints of the page file it goes
  with (checked on the whole files, before `--common` cuts them): a missing checkpoint (a MATCH nobody could check, or a DIFF without its lines) or an extra one (files
  from different runs) is exit 2. `make pc-ramhash` in line mode (`redux.lines.json` exists) requires the PC's line file: one missing after a run that wrote `pc.json` is exit 2, not
  a fall back to pages only.
- The JSON (`schema` 1): `side`, `hash` (algorithm, offset, prime, page size, pages, base, definition), `redux` (commit, mode, runs),
  `elf_sha1`, `selection`, and `checkpoints`, each `{n, kind: main|cd_finish, frame, state, window, stage, pages: [512 hex]}`.

**Line narrowing** (M7 ramline r1). The page is too coarse to name a cause, so every checkpoint also carries the hash of each 64-byte line (the
same FNV-1a 32 over 16 little-endian words; `redux/ramhash_fnv.lua` `line_hashes`, `redux_ramhash.py` `LINES_DEFINITION`, `ramhash.c` `pc_ramhash_line`).
Redux: the probe takes them at the same moment as the page hashes (Lua, 32,768 lines per checkpoint, the cost is in the hashing: the two-run
`redux_ramhash.py` takes about 100 s with lines, a little over a minute without), keeps them in memory and writes them in the final dump only (`MML_RAMHASH_LINES`
names the file; an error lands in the page log), `redux_ramhash.py` validates them against the page log (same checkpoint numbers, 512 x 64 hashes, an `end` line), checks the
runs identical and writes the compact `redux.lines.json`. Line hashes are stored for **every** page of every checkpoint rather than "for chosen pages", because which pages
differ is only known after the PC run and a second Redux run would double the time; the file is about 2 MB per checkpoint. The comparer narrows each DIFF checkpoint's pages
to line ranges `0xLO-0xHI (N lines): symbols`, the symbols being the sized symbols of `build/us/main.elf` (and, once the window holds the title/first stage, of
`ovl/st01.elf`/`st00.elf`, plus `support.elf`) the range overlaps: `name` when the symbol starts inside the range, `name+0xOFF` when the range starts OFF bytes into it
(at most three names per range and `--max-ranges` ranges per checkpoint are printed; the `--report` file has every range with every name). A page whose hash differs while every line hash matches is flagged `INCONSISTENT` (the line files do not belong to
the page files). Exclusions stay page-granular (a word or line range in `config/pc_ram_excluded.yaml` is not implemented: see "Attribution" for the two that need it).

**Attribution of the differences** [M] (`make pc-ramhash` on `88ad253`, 6 of 6 checkpoints reached, 0 match; diagnosis with scratch tools, not in the repository: a write
breakpoint of Redux over the ranges recording the last writing `pc`/`ra` per word, and `gdb` on `pc_game` for the PC values; single values only). The differing lines of
checkpoints 0 and 1 are all explained by these causes (counts are lines, 64 bytes; cp1 has 131 outside the excluded kernel/stack pages):
- **LOGO residue** (cp0: 32, every checkpoint: 32; cp4/5 in the window: 5,122). Redux's line equals its own checkpoint-0 line and the PC's is zero.
  *Measured* for `0x800F0000-0x800F07FF`: CD DMA channel 3 was pointed at `0x800F0000` 954 times between frames 722 and 1170, from `pc=0x800151CC`, which is code that
  exists there only while LOGO.EXE runs (ROCK_NEO.EXE overlays it later); the range's line hashes equal checkpoint 0's at all six checkpoints. *Not* established: who writes the
  range afterwards. The same breakpoint also saw 1,978 CPU stores into it (the first from `pc=0x801C0D88`, the last from `pc=0x80015214`) that were not individually attributed, so
  "no game code writes it later" is not claimed: unchanged *sampled* hashes do not exclude an intervening write that restored the same bytes (the limit stated at "Boot-rung RAM
  comparison" above).
  For the window the 13 ranges (`0x80108000-0x8010A23F`, ..., `0x801722C0-0x8018AFFF`; e.g. `0x80140000-0x80149FFF`, `0x80162000-0x80163FFF`) are a **supported hypothesis**, not an
  established fact: their lines equal Redux's own checkpoint-0 lines while the PC's are zero, and the title chunk does not cover them, so they look like LOGO's `CAPCOM20.STR`
  MDEC/STR buffers (the 16-bit pattern words `0x10841084`/`0x08420842` are in the partial lines). No writer trace or load-coverage evidence ties them to LOGO yet. Not excluded
  (proposal below), and nothing here is a ground for an exclusion by itself.
- **Kernel/BIOS state** (cp0: `0x80098730`; cp1: `D_80090EB8` and `D_80090EC0` (words written by BIOS routines at `0xBFC02240...` that the library's interrupt start-up calls),
  `D_8009AE30` (written by a kernel routine at `0x1440`, called from `SetPatchPad`), the event handles `D_80098708..18` and `D_800988D8`): the handle values differ (Redux: the game's own
  first event, opened first by `func_80012938`, is `0xF1000005` and the first memory-card event `0xF1000000`; the PC's lowest-free table gives `0xF1000000` and `0xF1000001`); the
  BIOS's allocation order is not established (not modelled: `libkernel.c` marks it [A]) and the game only passes the values back. `0x80098730` is crt0's saved BIOS return address.
- **Library-internal state** (about 70 lines at cp1; class not in H.2, proposed `library-state`): words the Psy-Q library keeps in its own `.data`/`.bss` (SPU/SS init
  (`D_80090464...`, `D_800A33E0...`), the CD command queue (`D_80091B48`), the GPU command queue (`D_80097720...`), the pad patch table, `SsSetTableSize`'s tables `D_800C1010...`); the PC has no library
  code, so none of it is ever written (the writer is a library function in every case, found by the Redux trace; no library code was read).
- **Documented HLE deviations**: the 8 ordering-table first words (`D_800C0C74`, `D_800C0D04`, `D_800A4F50`...) written by `ClearOTag(R)`: the original links the last entry to a 5-word terminator
  at `D_800977D4`, the HLE to the table's end ("libgpu HLE"); at cp3+ the in-place rewrite of the VAB heads by `SsVabOpenHeadSticky` (146 words in each of the two heads at
  `0x8014B000-0x8014B83F` and `0x8014F840-0x8015007F`: word 2 of every 16-byte record of the table, 128 words, and word 3 of 18 of them: Redux holds small counters `0, 1, 2, 3...` where the head
  has `0xFFFFFFFF`; the PC's stub leaves the head untouched, "libsnd/libspu stubs").
- **Host values**: `D_800D9BCC`/`D_800D9BD0`, `VSync(1)` (the scanline counter: the game stores it every frame; PC `0xDEF0`, Redux `0xBB03` at cp1).
- **Timing** (m7-timing r1; scratch tracer, nothing kept; every figure below is a Redux (BIOS not recorded, probably SCPH-7001), `-interpreter` measurement): from cp2 on the loop-pass counters and the buffer parity differ: `D_80098828` (the CD-ready callback's counter),
  `D_80098934`/`D_800C0CC4`/`D_800C0D54` (the double-buffer base and the two list heads), `D_80098960` (`0x1C` against `0x1B`: one pass), because the PC reaches each
  `Cd_request_finish` one loop pass later than Redux (cp2: Redux pass 42, PC 43; cp3 131/132; cp4 174/175; cp5 185/186; cp6 194/195; cp1 is pass 14 on both). Common time base:
  Redux CPU cycles / 3763.2 = model ticks, Redux vblanks counted from `main`'s entry, the pass counted at the loop top (`0x80011ce8`, the `PC_HOOK(frame)` point) against
  `pc_cd_now`, `pc_clock_vblanks` and the hook's count. The labels agree for the whole of request 1 (enqueue pass 1, ReadN pass 3, first sector 4, last 13, finish 14, on both).
  **The measured CD event latencies agree** (this is all the agreement claimed): ReadN to first sector 122-123 ticks on Redux against the model's 122 = `2 * PC_CD_ACK_TICKS +
  PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_2X` (the first response, then 2 sector periods, for the Setloc + ReadN call), the reposition 1800 ticks = `PC_CD_REPOSITION_PERIODS` 30
  periods, a sector 60 ticks, sector counts and Setloc LBAs identical for all six requests. The finish is a different matter and does **not** agree: request 2's ReadN-to-finish is
  8098.6 ticks on Redux (`8099.5 - 0.9`) against 8400 on the PC, 301.4 ticks (two vblanks) apart. That interval is the game's own finish scheduling (the frame-driven loader's
  state machine, `func_8001BB4C` state 3 then 4), not the drive's response, and it is the difference under investigation. The 0-1 frame gap (35 against 183) is Redux's
  BIOS memory-card wait (Redux's BIOS, probably SCPH-7001) before pass 1 (`pc = 0xBFC09xxx`, about 148 vblanks), BIOS time the PC does not have. The first pass-label divergence is request 2's sector callbacks
  (Redux pass 22, PC 23). **Supported explanation: the game's per-pass CPU time and the placement of callbacks relative to it are not modelled.** On Redux a vblank wakes the loop,
  the zero store of `Frame_vsync_count` comes about 5.4 ticks later, the pass's work takes 3.7-5.2 ticks (up to 60) and `ReadN` is issued 8.5-9.4 ticks after a vblank; on the PC
  ordinary CPU work takes no model time and is never interrupted asynchronously (only calls that advance the clock deliver callbacks: `VSync(1)`, CD polls, blocking CD commands,
  `pc_clock_advance`; the work's 1-tick `VSync(1)` and CD polls are all it spends), and `ReadN` is 1 tick after the vblank. On Redux 64 of 693 ready callbacks (9%) land inside a
  work window, i.e. between two statements of a pass; in the PC run measured here every ready callback arrived in the idle wait at the loop top (an observation of that run, not
  a guarantee: a callback can be delivered inside a pass by any call that advances the clock). A sector, `Pause` and the sync callback that arrive late in a pass can therefore sit
  before the loop top on one side and after it on the other. A replay with the measured per-pass delays charged (8 ticks at wake, the measured work at the top, scratch patch to
  `hooks.c`, reverted) made all of request 1 and request 2's sector callbacks agree and moved the first difference to cp2's finish; a one-off extra delay in pass 41 did not move
  it, and the RAM hashes still did not match (differing lines at cp1..4: 131/135/140/5332 before, 131/132/137/5329 with the replay). **Not established**: what orders the remaining
  finish difference (no event-order comparison or interleaved replay resolved it), and what timing granularity exact agreement needs (a per-pass constant, the measured delays
  at other sites or the work interleaved with the callbacks are all untested or insufficient so far). Also: Redux's vblank is 564,404 cycles = 149.98 ticks (564,404 / 3763.2), the
  model's 150; that is this cycle-counter observation, kept apart from the NTSC approximation in "Clock and pad". No psx-spx statement is contradicted; the question (compare
  timing-dependent words differently, model a per-pass CPU constant [A], replay Redux's pass timing in a test mode, or compare at state-based moments) is the user's; a constant
  or a replay is a hypothesis to measure, not a known fix. The writers `Cd_ready_cb_ring`, `func_80011C90`, `func_80053B40` are plain game code doing what the data says.

Tests: `tests/test_redux_ramhash.py` (the Lua hash against Python, the log, the runner with Redux mocked, output confinement, the
determinism failure, the line mode: the lines log, `--no-lines`, run-to-run line differences; hard-linked outputs, the all-or-nothing writer under write/fsync/rename failures,
stale results removed by a failing rerun and by a failed publication), `tests/test_ramhash_compare.py` (the list, the window rule, the verdicts, the line files' coverage, the report's
safety and its full symbol lists) and `tests/test_pc_ramhash.py` (the C writer's files against the
Python reference, the runner's exit codes with a stand-in program, and the real `pc_game` on the synthetic images: a whole-sector-truncated image (in the EXE, in the
root directory, in the volume descriptor), an extent past the end and a negative one each end in `pc_game: setup error: ...`, exit 2 (and `game_run.py` says exit 2, not
1), as do a 256-character `--ramhash` base name, a temporary name that is a link and a checkpoint-0 write that fails (a file size limit)); the C side is in `pc_cdtest`
(`src/pc/cdtest/exetest.c`: the loader, the bss choice, the disc-span errors incl. a file that shrank after it was opened, and the writer, whose open fails for an
unwritable directory, a link or hard-linked temporary file, a too-long name and a non-directory parent, and whose later checkpoint fails as a runtime `-1`); synthetic data only.

## Same-moment frames

M7 task 17. The vblank number is not "the same game frame" (the two time bases differ, "Boot-rung RAM comparison", Timing), so a picture of the PC's display area is
compared with Redux's at the same **game moment**: a point named by events both sides see, never by a vblank count. Both sides draw with a software GPU
(`gpu_soft`, Redux `-softgpu`), so an equal moment should give equal pixels. `make pc-frame` compares and says where it does not.

**The moment.** The two events are the game's own hooks: the top of a pass of the frame loop (`PC_HOOK(frame)` on the PC; on Redux the same instruction, `func_80011C90 + 0x58`,
checked against the built EXE: `lbu $v1, 0($s2)` after the `addiu $s1` that ends the set-up) and an entry of `Cd_request_finish` (`PC_HOOK(checkpoint)`; an Exec breakpoint on
Redux). A moment is `pass:P` (the P-th arrival at the loop top, 1-based, counted from the entry of `main`) or `cd:N+K` (the K-th loop top after the N-th entry of
`Cd_request_finish`, K >= 1). The frame is read at the loop top, i.e. what the display shows when the pass starts. `config/pc_frame_moments.yaml` lists the moments (name, spec, one line).

*Which anchor.* A pass number is the same game moment only if the passes are in step, and they are not: the PC reaches each `Cd_request_finish` a constant number of passes
after Redux ("Boot-rung RAM comparison", Timing: the game's CPU time between callbacks is not modelled). Measured at the four shipped moments: the PC's pass is the Redux pass **+2** every time (`cd:7+3` 207 against 205, `cd:7+300` 504 against 502, `cd:7+900` 1,104 against 1,102, `cd:9+300` 3,719 against 3,717), so the offset does not grow. The intro's animation follows the CD event (the story scene starts
when the chunk is loaded), so `cd:N+K` is the anchor the list uses; `pass:P` stays in the grammar for the moments before any CD request completes and for diagnostics. Pictures
taken at `pass:P` on both sides differ by an animation phase (`pass:400`: 6,926 px) where `cd:7+K` at the same K matches (`cd:7+300`: 0).

*The state check.* The two sides print the game's state at the moment and `frame_run.py` compares it before the pixels: `Game_stage`, the display buffer index (scratchpad byte 0) and
address (`D_80098934`), the window word at `0x80100000` (once either side holds a chunk id, a small non-zero number; while neither does it is what the memory held before, and is
not compared: the rule of `ramhash_compare.py`), the display state the game commanded through the GP1 port (display off from GP1(03h), start from GP1(05h), mode bits 0-6 from
GP1(08h); the probe watches the port, the PC reads `gpu_soft_display()`), and the pass counter (scratchpad u16 at 2) minus the pass number, which is the same on both sides (the
counter is `pass - 1`). A difference there is `DIFF <name>: the game states differ, not the same moment`, never acknowledged.

**Redux side.** `tools/pc/redux_frame.py` boots the disc with `redux/boot_smoke.lua` under `MML_SMOKE_NO_INPUT=1` (headless, `-no-ui -interpreter -softgpu`, no pad input at
all: the attract sequence plays as it plays; the smoke's state deadlines are off, the probe ends the run through `MML_SMOKE.finish`, the runner's wall-clock timeout, 600 s a run,
is the only other end) and loads `redux/frame_probe.lua` through `MML_SMOKE_PROBE`. The probe is passive: Exec breakpoints at `main`, the loop top and `Cd_request_finish`
(addresses from the ELF), a Write breakpoint on the GP1 port (it decodes the `sw` that stored, and keeps the display state), and at a moment `PCSX.GPU.takeScreenShot()`, which reads
the live VRAM at the display position with the size GP1 set. The 1555 data becomes 8-bit RGB as `src/pc/gpu/display.c` makes it, `(c << 3) | (c >> 2)` per channel, the mask
bit ignored, a display commanded off is black. Two runs (default and minimum: `--runs 1` is a setup error) must agree byte for byte, else FAIL; `redux.json` records `runs` and `run_to_run_identical`, and `frame_run.py` refuses a file that says fewer than two or not identical (rerun with `make pc-frame REDUX=1`). Output `build/pc/frame/redux.json` (schema 1: Redux commit, ELF SHA-1, per
moment the state words, the display area and the SHA-1 of its RGB) and `redux/<name>.png`, written through temporary files, fsync and rename; everything under `build/`, no
symlinks (every existing component of an output path from `build/` itself down is checked with lstat before anything is resolved, in both runners; `tools/pc/buildpath.py`, the one rule behind every runner's and wrapper's `under_build`: `redux_otmap`, `redux_ramhash`, `redux_frame`, `redux_libgpu`, `redux_libcd`, `redux_libsnd`, `redux_fncov`, `redux_vram`, `redux_gtemat`, `cd_check` and what imports it; each runner's `main` first collects every path it will write (derived directories and the files already in them, final logs and JSON, `--log`, the scratch parent: `buildpath.Preflight`, `cd_check.preflight` in the wrappers) and judges them all before the first directory is created, file written or subprocess started; final files are written without following a link, the open descriptor checked: `buildpath.write_output_file`), no hard links; `nice -n 10`, own process group.

**PC side.** `pc_game --dump-at MOMENT FILE` (repeatable; FILE under `build/`, validated with the `--dump-frame` destinations and the RAM outputs before anything is created) writes
the display area as an 8-bit RGB PNG at that moment and prints `pc_game: dumped moment <spec> (WxH) to <file>: pass=.. cd=.. since=.. vblank=.. stage=.. window=.. buf=..
counter=.. db=.. off=.. sx=.. sy=.. mode=..`; `--exit-after-dumps` ends the run (exit 0, `pc_game: dumps done`) once every dump is written (not with `--window` or `--ramhash`). The moments
come from the pass observer in `src/pc/runtime/hooks.c` (`pc_hooks_set_pass_observer`; `pc_moment_parse`, `pc_moment_met`), called at every loop top after the counters move and
before the frame bound; `pc_hooks_set_frame_limit` restarts the counters. A moment the run ended before is `pc_game: --dump-at SPEC: the run ended at pass N` (exit 1), a run that
stops at a `pc_missing_*` stub before it just ends there. `tools/pc/frame_run.py` runs it under `game_run.py`'s rules and compares per moment:

| result | meaning |
|---|---|
| `MATCH` | the states agree and every pixel is equal |
| `ACK <name>: N px differ, bbox, max channel difference [<class>/<R items>: reason]` | listed in `config/pc_frame_acknowledged.yaml` (class `gpu` with the R items of "Comparing with PCSX-Redux", `timing`, `functional`; reason; pixel count; a changed count is a DIFF; a listed moment that now matches prints a `note:`) |
| `DIFF <name>: ...` | an unlisted difference (a diff PNG under `build/pc/frame/diff/`, the Redux picture dimmed, the differing pixels red) |
| `PENDING <name>` | the PC run ended (at a `pc_missing_*` stub) before the moment; green unless `--require-all` |

**What was measured** (a sweep of 57 moments `cd:7+K`, K = 1..1200, and 10 `pass:P`, plus `cd:2+5` and the title). The list ships three intro moments whose frames match and the title logo, which differs by two
proven R9 ties (item 4, acknowledged). The other intro frames were looked at one by one; items 1-3 are why they are not in the list, and **none of them is acknowledged**, because
no cause below is proven for a moment that differs:

1. **Frames before the game's own first `PutDispEnv`** (everything before `cd:7+2`, and `cd:7+1`: 869 px, bbox `166,207-298,227`): Redux shows the picture that was left in VRAM
   before `main` (`now loading...`, 320 wide, start 0,0, set by code that runs before `main`'s first pass: the probe saw the display-mode writes `GP1 08h = 3, 1` with the pass count 0), the PC
   shows black and the 256-wide power-on mode: `pc_game` starts `ROCK_NEO.EXE` directly, where the disc runs `LOGO.EXE` first (the window word holds a LOGO leftover on Redux and zero on the
   PC for the same reason). Not a game difference; the list starts after the game's first display set-up.
2. **Text fades** (`cd:7+80`: 254 px, bbox `38,62-315,207`; `+95`, `+110`, `+125`, `+200`, `+260`, `+290`, `+299`, `+302`, `+305`, `+320`, `+350`, `+500`, `+800`: 734-6,527 px, the rows of the story text at a
   fade): the animation's phase differs by a pass or two. The PC frame at **the Redux pass number** is much closer (`cd:7+80`, Redux pass 282: PC pass 282 differs by 22 px, PC pass 284, the same
   `cd:7+80`, by 254; `cd:7+125`: PC pass 328 by 36 px, the anchor's pass 329 by 927), but not always the same pass (282 for the first, 328 for a Redux pass of 327): the state is time, not pass, driven,
   which is the per-pass CPU time the model leaves out (the m7-timing finding). Moments that do not sit in a fade match (`+3`..`+12`, `+300`, `+301`, `+900`).
3. **The airship** (1-4 pixels in one or two rows at the sprite's edge in nearly every frame with the sprite on screen, max channel difference 16-99; none at `+300`, `+301`, `+900`): the primitive
   that covers the differing pixel is a flat modulated textured quad (`GP0 2Ch`, neutral colour 128) whose edge-on view is 1-2 pixels wide and 6 high with a UV span of 19 by 65 texels: every pixel
   steps over about 20 texels, so a texel off by one is a large colour step. `gpu_soft` samples a texel at the pixel's integer position (psx-spx gives no sub-texel rule, a CHOICE) with the 16.16
   gradient it copied from Redux (R9), which "Comparing with PCSX-Redux" lists as inexact "at ties". That fits, but a replay of this quad through `make pc-vram`'s player (VRAM plus the words) was
   not done, so it is an attribution by geometry, not a proof, and it is **not acknowledged**.
4. **The title logo, `cd:9+300`** (Redux pass 3,717, PC 3,719: the constant 2; 322 px, rows 201-224, max channel difference 156; the state words agree). Every differing pixel lies on
   two primitives of the frame, and both are exact ties of the interpolation. (a) The background is an untextured Gouraud quad (`GP0 38h`, y 162-240) whose green goes from 0 to 255:
   at row 201 it is 255 * 39 / 78 = 127.5 exactly; 127 and 128 fall on different 5-bit steps (15 and 16), so the whole row differs by one step (ours 123, Redux 132 in 8-bit green). The
   other tie rows, 175 and 227 (42.5, 212.5), fall inside one step and cannot differ. (b) The text is a 1:1 modulated textured quad (`GP0 2Ch`, 256 x 24 texels on 256 x 24 pixels):
   u runs 0..255 over 256 pixels, so u = 255/2 at x = 160, the only column with a tie. Redux samples texel 159's column (the pixels equal their left neighbours'), `gpu_soft` texel
   161's; only the two rows whose neighbouring texels differ show it: (160,222) and (160,224). That is the "inexact at ties" residual of R9 that `config/pc_vram_acknowledged.yaml`
   lists scene by scene (`gouraud-quad`, `tex-quad-*`), so it is acknowledged here as class `gpu`, R9, 322 px (not a replay of these two primitives through `make pc-vram`'s player:
   the arithmetic above is the demonstration, and a count that moves is a DIFF).

5. **The New Game menu, `cd:9+405`, `+450`, `+700`** (reached by pressing START at `cd:9+400` on both sides, "Scripted input"; own moments file, `Game_stage` 0, window `0x14`, buffer, display start and mode
   agree; Redux pass = PC pass - 2 at the CD event, as before): 320 px each, one row, `0,201-319,201`, max channel difference 9, the same row as item 4(a). At `cd:9+450` the GPU input of the
   frame was captured (`pc_game --press cd:9+400 START --dump-gpu-at`, then `redux_gpucap.py --reuse`): gpu_soft's replay reproduces the PC picture, Redux's GPU on the same 15,594 words
   reproduces Redux's own in-game picture, and the two renderers differ by those 320 px on the PC's input. That is what was measured: **the renderer difference on the PC's words reproduces the
   visible residual**. It does not prove that the game's word stream or the VRAM behind it are identical to Redux's (different streams or invisible VRAM contents can render the same picture, and
   no word-for-word comparison was made here: `--redux-words`). The differing row lies on the frame's full-width Gouraud background quad (174 px), a semi-transparent quad (134 px) and 6 textured quads (12 px) drawn over it:
   probably the same interpolation tie as item 4(a), by geometry (width 320, height 78, row 201 = the middle of y 162-240); that attribution is inferred, not replayed through `make pc-vram`'s player. Not in the shipped list or the acknowledged file (the menu moments are in no shipped list); the count is 320 at all three moments.

6. **After the closing ring, `cd:13+10` and `cd:14+200`** (own moments file; the Redux run reaches both, unlike `cd:12+1500`, which `frame_probe.lua` cannot reach because it counts from the last CD event and
   CD 13 comes about 1,485 passes after CD 12): `cd:13+10` (`Game_stage` 7, window `0x1A`) **matches**; `cd:14+200` differs by 322 px, bbox `0,201-319,224`, max channel difference 156, the same
   numbers as item 4, which fits the title logo being on screen again (the picture was not looked at, nor a GPU capture taken), so it is probably the same R9 tie class.

Result (`make pc-frame`): `pc-frame: 4 moments, 3 match, 1 acknowledged, 0 unexpected, 0 pending (Redux 6a5223a1 -interpreter -softgpu)`, ~6 min with the Redux run (two runs of the 3,717-pass
title moment), ~15 s with `redux.json` kept; the pictures are game output under `build/` and are not committed.

**Other moments.** `make pc-frame` takes the list from `config/pc_frame_moments.yaml`; `.venv/bin/python tools/pc/redux_frame.py --moments FILE` and `frame_run.py --moments FILE --only NAME`
take another list (the same format) for a sweep; add a moment to the shipped list only when it matches or the difference is explained as above. The airship's 1-6 pixel differences (item 3)
may be the same tie class (the sprite is a 1:1-ish textured quad whose gradient steps over many texels); that is open until a frame is analysed the way item 4 was.

Tests: `tests/test_pc_frame.py` (the grammar, the picture conversions and PNG reader, the probe log and its validation, the runner with Redux mocked, `frame_run.py`'s comparison and CLI with `pc_game`
mocked, the real `pc_game`'s `--dump-at` argument errors, static checks of the probe), the C side in `pc_padtest` (`pc_moment_parse`, `pc_moment_met`, the pass observer, the counters).

## GPU input capture

Measured for M7 task r9cloud-r1 ("is the cloud-edge difference at `cd:12+1100` gpu_soft's R9 residual?"). The tool is `.venv/bin/python tools/pc/redux_gpucap.py` (a row in `CLAUDE.md`'s command table);
nothing it writes leaves `build/pc/gpucap/` (captures, scenes, VRAM images and pictures are game output, never committed).

**Method.** (1) `pc_game --dump-gpu-at MOMENT FILE [--gpu-lead N]` (default lead 3 passes; `src/pc/gpu/gpucap.c`) records every GP0/GP1 word `gpu_soft` receives from the first pass of the lead to the
moment, behind a 14-chunk prefix that rebuilds the state at the start of that stretch (GP1 reset, fills, one upload of the whole VRAM, the six E-words, the display GP1), as a `GPUSCN02` scene
(the format of `make pc-vram`; chunk = `kind<<24 | n` + n words; kinds 0 GP0 command, 1 GP1, 2 GP0 image data, 3 GPUREAD, 4 capture metadata: not GPU input, no player feeds it to a GPU; `GPUSCN01`, which has no kind 4, is refused by name). (2) `pc_gpusoft --play-scenes` (`src/pc/gpusoft/playscenes.c`) plays the scene
through `gpu_soft`: (a); its VRAM hash must equal the game run's, which proves the capture exact. (3) The existing player (`tools/pc/redux/gpu_player.S`, a `BIG_INPUT` variant with a larger input
buffer) plays the same scene through Redux's GPU: (b). (4) `--redux-words` boots the game in Redux (`redux/gpuwords_probe.lua`, passive: it walks the OT chain at every `DrawOTag` of the lead window,
logs each packet with its OT slot, takes the screenshot at the moment, writes the log, pauses, and the runner reads the whole VRAM through Redux's web server, `GET /api/v1/gpu/vram/raw`; Lua has no
VRAM accessor) on a private copy of the disc image. The runner prints (a) vs (b) on the same words, (b) vs Redux's in-game picture, (a) vs the PC's picture, each by pixel count, bbox, channel steps and
the primitives (kind and count) whose bounding boxes hold the differing pixels, the whole-VRAM differences by 64x64 block, and the first OT command at which the two GP0 streams differ (slot, kind, size and decoded vertex coordinates; **never packet words**: those stay in the scene file and the optional words log under `build/`).
Exit 0 measured, 1 not exact or a run failed, 2 setup.

**What the command comparison covers (OT input only, partial).** Redux's probe sees only the ordering-table chain at `DrawOTag`; the PC's capture also holds what libgpu sends directly (`PutDrawEnv`,
`LoadImage`, `ClearImage`; `PutDrawEnv` can send a direct `60h` tile), the upload data and every GP1 word. Comparing the two lists whole made the first "difference" a direct PC command. So both sides are
restricted to OT input: `gpu_soft_sink` (the `DrawOTag` path) announces each OT packet to the tap (`GPU_SOFT_TAP_OT_PACKET`) and the capture records, before that packet's words, a **metadata chunk**
(kind 4, one word: the packet's word count). The GP0/GP1 words in the scene are exactly the words `gpu_soft` received (an upload whose header and data come in two packets stays intact, and a game's own
NOP, direct or in a packet, is a command like any other); `pc_gpusoft`'s player skips kind 4 (`playscenes.c`) and `redux_vram.make_pack` leaves it out of the guest's input, so no GPU ever sees it. The
reader (`pc_commands`) takes the next `count` words of command and image chunks as the packet's (a command recorded when it completes may take words of two announced packets) and treats the rest as direct;
counts that do not frame the commands are an error. The report is headed "command comparison, OT input only (partial)", counts the direct commands by command byte as not compared, and never claims all GPU
input equal or different. Chosen over capturing Redux's direct writes (breakpoints on the GP0/GP1 ports for the whole lead: heavy and slow) and over an in-band marker word (a NOP the game itself sends cannot be told
from it, and it shifts an upload that continues across packets: the r2 review). The packet's address is not recorded (the PC side has no PS1 address for it; Redux's side has one). Equal OT lists plus a
direct PC command are reported as equal OT input.

**Output confinement.** `pc_gpusoft --play-scenes FILE DIR` is confined by the C command itself (`playscenes.c`, `outpath.h`, `framedump.h`): DIR must be an existing plain directory under the repository's
real `build/` (it no longer creates it), every `DIR/NNNN.vram` is preflighted before anything is created (no symbolic link, no hard-linked file, no truncated path, not FILE itself), and each is
published through a temporary file and a rename. `redux_gpucap.py` rejects, before any write, a collision between an input (the cue and the BINs it lists, the capture program `build/pc/pc_game`, the image `game_run.py` opens by default, ELF, EXE, scripts, exporter, Redux, the reference picture) and an output or between two outputs (resolved path and file identity), and loads
`--redux-picture` before anything is created.

**Redux's web server.** The pinned build (6a5223a1) binds `0.0.0.0` (`WebServer::startServer`, a literal; there is no option; measured: `/proc/net/tcp` shows the listener on `00000000`) and the API
has no authentication. `tools/redux-patches/0002-webserver-loopback.patch` makes it `127.0.0.1`; `make redux` applies it. `redux_gpucap.py --redux-words` therefore refuses (exit 2, before any
subprocess) unless the Redux binary is the one `make redux` built with the current patch set: `tools/build_redux.sh --check-stamp pcsx-redux-build` (read-only; its `BUILD_ID` covers `tools/redux-patches/*.patch`)
exits 0, and `--redux` is that binary (`bin/pcsx-redux/pcsx-redux`). `--allow-open-webserver` runs anyway with a warning line that the API listens on every interface for the minutes of the run. There is no listener
watcher and no signal sent to any process.

**Result at `cd:12+1100`** (display 320x240; PC pass 5559, Redux pass 5556).
- (a) PC picture = gpu_soft's replay (hash 0x558e66d1 = the game's). The capture is exact.
- (a) vs (b), the same 2,022 words: **30 px** (29 px on 15 textured quads `2Ch`, 1 px on one `2Eh`), bbox (2,3)-(312,237), max channel difference 189. That is the whole renderer difference.
- (b) vs Redux's in-game picture: 3,452 px (2,917 on 13 `2Eh` quads, 261 on 19 `24h` triangles, 226 on 23 `2Ch`, 48 on one `26h`), all above row 140, bbox (0,19)-(286,127): Redux's GPU does not reproduce
  Redux's own frame from the PC's words, so the difference is above the GPU. It is **not R9**.
- Redux's screenshot is exactly its VRAM at display start (0,256); the PC's captured display start is (0,0). The PC's buffer 0 equals Redux's buffer 0 to 89 px; the whole-VRAM difference of 3,628 px
  lies in buffer 256 (the blocks (0..320, 256..383)). Redux's frame displayed at `+1100` differs from its own frame at `+1101` by 3,549 px, while the PC's frames at `+1100` and `+1101` differ by 60.
- The command streams (r1's comparison mixed the PC's whole input with Redux's OT packets only; read it as **OT input only, partial**: it does not cover upload data or GP1, and the direct commands were not seen on Redux's side): of Redux's 2,009 commands in the 3 passes, 1,909 equal the PC's word for word; the displayed frame's (last pass) are identical. What differs is outside the OT: the direct GP0 words
  (`PutDrawEnv`, the 256x16 `LoadImage` at (0,240) around the cache-clear `01h`) and, in the first of the 3 passes only, the 32x32 sky tile rectangles (`64h`): the PC has 80 at x = 0..288, Redux 88 at
  x = -1..319, a one-pixel scroll phase.
- **`cd:12+1101`** (PC pass 5560, display start (0,256)): (b) vs Redux's picture **MATCH**; (a) vs Redux's picture **29 px**, the same textured-quad residual as (a) vs (b) (28 px on `2Ch`, 1 px on `2Eh`).

**Verdict.** At `+1101` the PC and Redux agree to the 29 px the renderers differ by on the same words (the tie residual of R9 on textured quads, already acknowledged scene by scene in `config/pc_vram_acknowledged.yaml`).
The 3,4xx px at `+1100` are not gpu_soft: the two runs display different frames of the cutscene at that moment (Redux shows a frame of buffer 256 that is neither of the PC's two), a one-pass / sub-pass timing
or animation phase (the sky scroll differs by one pixel; the CD event 12 arrives at pass offset 3, not the constant 2 of the other moments). Cause above the GPU is not isolated further. Proposal (not applied): in
`config/pc_frame_acknowledged.yaml`, `cd:12+1100`, class `timing`, ~3,482 px, "the PC and Redux display different frames at this pass (frame phase, 1-px sky scroll); the GPUs agree to 29 px on the same words
(`make pc-gpucap`-style capture at +1101)". No synthetic `pc-vram` scene is needed: (a) vs (b) already runs on 98 scenes and the 30 px are the known textured-quad ties.

Tests: `tests/test_redux_gpucap.py` (parsers, the OT-only comparison and its framing, no packet words on stdout, collisions (the cue's BIN and the capture program included), the web-server rule and `build_redux.sh --check-stamp`, a whole mocked run, the `pc_game` argument refusals), `tests/test_pc_gpusoft.py` (the recorder and the player in `pc_gpusoft`, and the `--play-scenes` refusals).

## FUNCTIONAL equivalence tests

A FUNCTIONAL function (`#ifdef NON_MATCHING` C, `docs/PLAN.md` REQ-5) is compiled by the PC build and by the PS1 non-matching build (`configure.py` passes `-DNON_MATCHING`: `make nonmatching`/`make nonmatching-check`); the default matching build selects the asm branch, so `make check` does not validate the FUNCTIONAL C, and nothing there ever runs it. `pc_functest`
(`src/pc/functest/`, in `make pc-test`; `tests/test_configure_pc.py` covers its build edge) is the native test that does: it links the game's C the way
`pc_game` does (`libpcrt.a`, `libgame.a`, `libpcovl.a`, `libpcstubs.a` in one `--start-group`, `syms.ld`, `arena.ld`, `--gc-sections`; no SDL3, no `pc_main`),
so a test calls the real compiled function, `NON_MATCHING` body and `PS1_P`/`PS1_A` translation included, on synthetic PS1-layout data it writes into `ps1ram`
(no game data). Prints `pc-functest: PASS (N checks, M function(s))` / `FAIL (...)`, exit 0 / 1; `--list` names the tests, `--only FUNCTION` runs one.
A call that leaves `ps1ram` (a wrong table address, a mutated stride) stops the program through `ps1_fatal` before any PASS line: that is a failure too.

**The rule for a test:** the expectation never comes from the C under test. It is derived from the original asm, read instruction by instruction, and where
the data allows it also by construction (the test wires each case to a result it knows and the function must return exactly that). The first test,
`func_8002D22C.c` (the packed-index entry lookup), does both: every index byte at its edge values (0, 1, 0x7F, 0x80, 0xFF) in every combination, the bits
the masks must drop (bits 14/15 belong to byte 1 and must not reach byte 2's column, bits 24..31 pick the table only), the 0x14-byte row stride as an
aliasing pair, a model reached through its KSEG1 alias, and 150 seeded random indices (1,764 checks). Hand mutations of a scratch copy of the C (a mask
`0x3FF`, a row stride `0x18`, an entry stride `0x10`) each fail the test.

**Adding a function:** one file `src/pc/functest/<function>.c` with `void functest_<function>(void)` (checks with `FT_CHECK`), its declaration in
`functest.h` and one line in the table in `main.c`; `configure_pc.py` picks the file up by directory, no build change. A function that calls asm functions
runs against the closure's `pc_missing_func` stubs (loud abort), so test such a function only once its callees are C or give the test the data they need.
The `.c` file may not hold a `0x80xxxxxx` literal (`make pc-check`, rule `addr`): use `PS1_KSEG0_BASE + RAM offset`.

**Tested so far** (fifty-three functions, 3,120,832 checks in all, with `make pc-test`'s `pc-functest: PASS (...)` line the authority): `func_8002D22C` (above); and, from the
boot/title rungs of `build/pc/fncov/default.json` (leaf, or calling only C), `func_800176DC` (32-byte block copy: the whole block is read before it is stored,
so overlapping ranges, with the asm's loads and stores as a model on a shadow image; 420 checks), `func_80017734` (the loader's page set: 32 pages LSB first,
0x200 bytes each, the inner loop's compare before its delay slot gives 16 blocks, the set cleared; every single-bit set and its complement, edge and random
sets; 474), `func_8001782C` (`dst &= ~src` over 64 words in order: the 100 edge-value pairs, `src == dst` giving zeros, every overlap delta; 1,450),
`func_800179FC` (the palette darkening: every one of the 65,536 colours at seven levels around both thresholds incl. a negative one, run 1 reading run 0's output,
the table's stride of 4, random positions; 4,234) and `func_8001F798` (the stage copy: all 64 stages with entries of their own, counts 0 and below and at
their edges, KSEG1 addresses, odd halfword alignment, the forward smear, the entry's count, source and destination words as the copy's destination (the asm re-reads all three per element: source and destination before the halfword is read and stored, the count after; 159). Round 2 added `func_800176A4` and `func_800177CC` (the 16-byte block copy and the inclusive word clear: counts, overlaps, the pointer compared before its
delay slot's increment; 415 and 468 checks), `func_8003A218` (the shorter arc on a circle of 0x1000: all 4096 x 4096 masked pairs with random bits above bit 11,
the camera word through its symbol's offset; 8,144), `func_80031824` (the pool free: slot = offset / 960 by the multiply-high, every slot 0..31 at three byte
offsets against edge and random pending / in-use words, only the one byte and the pending word change; 14,160), `func_8001A6DC` (the interpolation of
`func_8001A63C`, a C callee: the /128 rounding toward zero, the sign crossing at n = -1, tables of offsets (formula) and random tables (32-bit model),
shift amounts kept below 32 because the C's shift by more is undefined; 86,853) and `func_80031418` (the pool allocation: the first clear bit among
bits 31..16, the low 16 bits ignored, a full word returning 0 with nothing written, the eight fields; 2,044). Each expectation is derived from the
asm twice (by construction, and an instruction-by-instruction model in the test) and was shown to catch hand mutations of the C (2-5 each, in the tasks' reports).
Round 3 added the four remaining pool allocators of `func_80031418`'s family and two more title-rung functions: `func_80031498` (4 records of 0x5A4 bytes, in-use
word D_80098B20: only the top 4 bits are looked at, the low 28 are kept in the stored word, the eight header fields incl. +0x74 / +0x78; 1,784 checks),
`func_80031618` (two banks of 32 records of 0x48 bytes, in-use words D_80098838 / D_8009883C: bank 0 first, record = (i + 32 bank) * 0x48, the bank's own
word updated, six fields, every pair of 12 edge words, bank 0 full, only record k free / used for all 64, random pairs; 3,616), `func_800316BC` (16 slots of
0x24 bytes, D_800987EC, six fields; 2,120), `func_80031734` (32 records of 0x50 bytes, D_800989CC, six fields, the whole word used; 2,568), `func_8001DCD0` (clear
scenario flag n: byte n >> 3, bit 0x80 >> (n & 7), and for 0x500..0x51F the first entry n - 0x4FF of the 32-byte and of the 3-byte list, with duplicates, hits
in either or both lists and values just outside each list's ends; every argument 0..0xFFF, random lists; 30,162) and `func_80039820` (the camera reset: the
sign-extended player position into the three camera triples, yaw + 0x800 as a 32-bit word, the constants and byte stores; all 12^4 edge combinations of the
four input halfwords plus random ones, the full images of four areas compared; 197,904). Same method and mutation rule as before.
The stage rung added the first overlay test, `st00_func_80117740` (calls the overlay's own `st00__func_80117740`: a burst of up to 24 effects from
`func_80031618`'s pool, no `rand()` drawn for a pass whose allocation fails; the pool, the in-use words, the effect record and the generator's next 8 draws
against an asm model, every free count 0..64, scattered and edge patterns; 1,211 checks; m7-stage14).
Round 4 (functest4) added six more leaf functions of the boot, title, stage-load and stage rungs, each with two independent expectations (by construction and an
instruction-by-instruction asm model in the test) and 2-7 hand mutations that fail the test (in the task's report): `func_80031AA4` (the pool release: eight pending
words cleared into their in-use words, pair by pair, every other byte kept; 2,424 checks), `func_800196A0` (the two sets of ten POLY_FT4 texture fills: strips, the
narrow last strip, the second row at 0x77, the page field, a full-image compare over four starting images; 320), `func_8005DC10` (the stage-table lookup: the byte
loaded unsigned against `Game_stage` loaded signed, the 0xFF terminator tested first, decoy rows, a zero argument, every row; 31,392), `func_8004E304` (the box
clip: strict edge tests with the 16-bit wrapped subtractions, both edge positions, the scratchpad offsets and outputs; a case whose 32-bit product wraps is judged
by the asm model alone, the PC build being `-fwrapv`; 237,019), `func_8003A154` (the yaw limiter: every branch, the wrap ties, negative steps, arguments of 2^30
and more judged by the asm model; 77,804) and `func_800679B8` (the frame counter as hh:mm:ss digits and glyph bytes: multiply-high divisions against 64-bit
formatting, every second of two hours, every hour boundary to 140 h, random 32-bit counters; 48,336).

Round 5 (functest5) added six more functions, again with two independent expectations and hand mutations that fail the test (4-5 per function that were run, in the task's report): `func_80022FD4`
(title rung; the title records' fill: the guard bytes, the zeroed words, eleven 0x38-byte records, the flag-byte branch, KSEG1 sources whose stored pointer comes back as KSEG0; 4,044 checks),
`func_8002D0D0` (title rung; the two shift-block loops: word positions and strides, header counts, the offset sum; 1,720), `func_8002D004` (title rung, calls `func_8002D0D0`; the offset
(x / 6) * 0x3300 | (x % 6) * 0x2A by the multiply-high against a 64-bit division, every x below 700, edge and random 32-bit values; 12,538), `func_80017B24` (boot rung; the fade overlay's tile and
mode packet: the enable halfword, the colour bytes, the buffer index 0..255, the OT link; 2,935), `func_80012BC4` (boot rung; the four thread slots, the TCBs' status words, the nine routine words,
the running-slot word, KSEG0 and KSEG1 table words; 804) and `func_8005D298` (title rung; the sprite quad: every POLY_FT4 field, the size override, the 8-bit texture sums, the OT link, two calls in a row,
the advanced primitive pointer, a KSEG1 pointer coming back as KSEG0; 4,885). Findings: (1) `func_8002D0D0` reads the block's pointer B once, the asm re-reads it after the first loop; the two differ only when the
block lies inside array A (the asm stores through the new word); that probe is in the test, off by default (`PC_FUNCTEST_PROBE_ALIAS=1` shows it); the only caller, `func_8002D004`, passes the two fixed blocks, and
whether array A can ever contain one is not settled: the shipped HEAD00/HEAD01 chunks that hold them load with their arrays clear of both blocks (functest5 review), but a write through a pointer elsewhere is not excluded, so nothing was changed. (2) `func_80022FD4` and `func_8005D298` keep a KSEG1 pointer as it is in the asm; the PC build's `PS1_A` answers KSEG0, which the tests expect.
(3) Two mutations of the C are equivalent mutants (no input shows them): the sign extension of the halfword fields of `func_8005D298` (only the low 16 bits are stored) and of `func_80022FD4`'s `h1C << 16`.
Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_80012BC4` 1 (`func_80011F04`), `func_8005D298` 21 `jal`, `func_80022FD4` 25 (all in overlays), `func_8002D004` 2, `func_8002D0D0`
2 (both in `func_8002D004`), `func_80017B24` 1 (`func_80011C90`); the arguments they pass were not audited, so no input bound is claimed.
The stage rung's second test, `func_80044C94` (m7-stage15; the effect record's set-up by its kind byte: every value 0..255 of the byte, the three source bytes at
their symbols' offsets, guard bytes around the record, an asm model in the asm's branch order and a table by construction; 8,192 checks).
The stage rung's third, `func_800323FC` (m7-stage17; the actor record's second animation tick: hold count at +0x101, entry at +0xFC; every control byte, holds
1, 2, 0, 0x80, 0xFF, 7 and random, three fills, and non-transition cases whose entry address lies outside RAM: the asm follows the entry only when the hold
count reaches 0, so the C must not translate it earlier (m7-stage17 r1 review); 19,696 checks).
The stage rung's fourth and fifth (m7-stage18): `func_800329D4` (the pose frame decoder: every animation number 0..255 for the first frame, the four
flag combinations at +0x170/+0x171, three scratchpad fills, same-slot cases; a 64-bit window on the bit stream and the asm's word masks as two models;
13,312 checks) and `func_800325D4` (the pose chain with its real callees: the record, scratchpad 0xC0..0x200 and the stack area compared; modes, shift
bytes and scales at their edges plus 200 random cases; the sine table `D_80092348` filled from a formula through its symbol; the four libgte matrix calls
run on the HLE in both models, so the HLE itself is `make pc-gtemat`'s to check, not this test's; 3,605 checks).

Round 6 (functest6) added six more, again with two independent expectations (by construction and an instruction-by-instruction asm model in the test) and 2-5 hand mutations of the C that fail the test (in the task's report): `func_8004E490` and `func_8004E750` (stage rung; the left- and right-leaning slanted-wall box clips behind `func_8004E304`'s table `D_8008AA24`, entries 2 and 3 of the type's high nibble: the sign flip at 0x25 / 0x35, the four scratchpad offsets, the interpolated edges by truncating division, the three-way return, inverted and degenerate boxes, raw halfword edges, 40,000 random cases, a case whose 32-bit product wraps judged by the asm model alone; 364,694 and 364,049 checks), `func_8002D320` (stage rung; the blend of two keyframes: destination and source record of 0x14 bytes from the two halves of the argument, counts of the two lists in two bytes, two words of each 12-byte entry plus the offset, indices up to 0xFFFF, list layouts that overlap or coincide, list addresses that are no RAM address behind a zero count; 13,406), `func_8005DCDC` (title rung; the map bitmap's visited bits: the gate bit 0, the cell by floor division by 512 of two signed halfword differences, nine signed offset pairs, the unsigned bounds against the row's width and height, the byte at (w * y + x) >> 3 and the bit of the COLUMN (x & 7), which differ from the byte's own bit index unless the width is a multiple of 8; the largest map's last cell (254, 254) reached with origin -32768 and position 32767 (base cell 127, offset 127: byte 8128 loses 0x02) and the same inputs with width or height 254 rejected; 75,691), `func_80039A60` (title rung; the ring's head record and its command: the count word decremented before the record is read, commands 0..6 and unsigned larger ones, the 57-word copy both ways, the mode byte at +5 of the source block, compared in every case; 21,277) and `func_8001E6C0` (title rung; the camera move's start: eighteen word stores and two byte stores at their symbols' offsets, 16-bit shifts of the whole register, 12-bit masks, the callee `func_800398E0(0)` doing nothing; 12,517).
Findings: (1) `func_80039A60`, command 4 with a nonzero count (**fixed by task camalias**): the asm copies D_8009A478 to D_800A3958 and THEN sets the mode byte D_800A395D (inside the destination block, at +5) to 4; the C declared the byte as its own object, so the host compiler stored it BEFORE the copy and the copy's byte won (the PC object had the store ahead of the block stores in commands 3 and 4; command 3 came out right only through the schedule). The C now writes the byte through the block (`*((u8 *)D_800A3958 + 5)`, PS1-layout) after the copy; the test compares the byte in every case of the default run, its `PC_FUNCTEST_PROBE_ALIAS=1` probe is removed, and moving the byte's store ahead of the copy in the C (test unchanged) fails 313 of 21,277 checks. The only caller is `func_80038894` (a script over `asm/us/**`); which commands the queued records carry at run time was not audited. (2) `func_8002D320` loads the four list addresses before loop A in the asm and list B's after it in the C; they differ only when loop A's output lies on the destination's or source's B-address word (the same probe variable shows it); nothing in the shipped data was checked for such a layout. (3) The wall clips are reached only through `D_8008AA24[(type & 0xF0) >> 4]` called with the type (< 0x100) in `func_80048EA4` (C; the eight asm functions that also read the table (`func_8004920C`, `func_80049470`, `func_80049C54`, `func_8004AF28`, `func_8004B6AC`, `func_800514FC`, `func_80052674`, `func_80052B04`) were not audited); the test also feeds arg1 values the game cannot (negative, 0x125); the C caller guards `type < 0x100`. (4) `func_80039A60`'s head `D_80097D6C` is stored only with 0 (`func_80039A38`), so the test's other head values are beyond the game's. Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_8002D320` 132 `jal` sites, all in stage overlays, `func_8001E6C0` 89 (86 in overlays, 3 in main), `func_8005DCDC` 1 (`func_8005DCB4`), `func_80039A60` 1 (`func_80038894`), `func_8004E490` and `func_8004E750` no `jal`, one data word each (the table above); the arguments they pass were not audited, so no input bound is claimed beyond what the findings say.

Round 7 (functest7) added six more, again with two independent expectations (by construction and an instruction-by-instruction asm model in the test) and 5-9 hand mutations of the C per function that fail the test (in the task's report): `func_8004B1E0` (stage rung; the 0x101-window cell test of a position against the column/row grid, the unsigned compares, the 16-bit grid sizes up to 0xFFFF, the tile read as a signed halfword, the duplicate scan and the stored low 16 bits; 158,503 checks), `func_8005C8A4` (title rung; the menu's repeat step: the player gate, the limit byte against 7, the two H cases, the byte counter's wrap and the step looked up through `func_80037604`; 220,057), `func_80052528` (title rung; the four actor pools, 2/16/4/32 records at their strides, each with its own in-use word tested by a variable shift, the callee `func_80052644` run for real on records that match and records off by one bit; 94,418), `func_80067E6C` (boot rung; the fifteen records filled from five tables, or restored by the 0xF0-byte copy for any nonzero argument; 189,962), `func_800664BC` (boot rung; every field of the Game_work reset and the mode byte from the flag byte's sign and the unsigned stage halfword; 276,188) and `func_80042238` (title rung; every branch of the record check with the real `func_8004324C` and the sound stub's two key-offs; 128,044). No C-versus-asm difference was found. Limits: the sound stub records only the call count and the latest argument, so a change of the first key-off's voice in `func_80042238` alone is not seen (the count, the order and the last voice are). Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_8004B1E0` 7, `func_8005C8A4` 0 `jal` and 1 data word (`D_8008D7C0`, a table of routine addresses), `func_80052528` 28 (18 of them in overlays), `func_80067E6C` 1 and `func_800664BC` 1 (both in `func_80015634`, which passes `func_80067E6C` the low bit it just tested: only 0 and 1 reach it), `func_80042238` 160; the other arguments were not audited, so no further input bound is claimed.

Round 8 (functest8) added six more, again with two independent expectations (by construction and an instruction-by-instruction asm model in the test) and per-edge hand mutations of the C that fail the test (in the task's report): `func_8001DA8C` (boot rung; the Sce flag set with its list and sum side effects: the flag-bit area, the three list modes, the dependent clear through `func_8001DCD0`'s model, the special values around 0x528 and 0x53A..0x5C3; 93,636 checks), `func_8001F5E4` (title rung; three sound ids kept in step with three Player_work bytes: the signed byte indices, the byte halved by the arithmetic shift, the signed compare of the third against 2, the equal/different states of the three remembered ids and the kind-6 records `Cd_enqueue_6` appends in order; 80,887), `func_8002E7A8` (boot rung; the actor-pool reset: the eight pools' zeroed ranges to the word, the record kind/index bytes at +1, the 16 zeroed counter words, the player pool only for a nonzero argument judged on the full word, the two last zeroings; 142 checks of two 0x2D400-byte windows each), `func_80033A28` (title rung; the animation-frame unpacker: 75 12-bit fields packed LSB-first by an encoder in the test, the sign-extended first vector, the skipped pad halfwords, the in-place read/write overlap between the unpack and its own input, every one of the 65,536 index pairs of the two tables, tail bits set and clear; 137,682), `func_8002FA38` (title rung; the entry lookup: the class of the type byte through the C `func_8002FE74`, the 0x60 to 0x10 remap on byte 2 at 0x80, null and non-null keys, signed counts, matching entries just beyond the count, every class's effect, the not-found stop at the trap address caught by the fatal hook; 59,181) and `func_80014394` (not in the fncov rungs, which stop short of it; the PC run reaches it on the title demo's path; the two textured quads and their OT link: every packet byte, the library's page and clut values, the pad halfwords left alone, the link and length bytes at the edge values, packets and buffer at several places; 1,522; **a real difference, kept out of the default run**: with the primitive pointer word at scratchpad 0x70 in the uncached view (KSEG1) the asm advances the address as it is and stores it back as a KSEG1 address, the C stores the KSEG0 address of the same place (`PS1_P`/`PS1_A`); the packets and the table entry come out the same, only the pointer word's top bits differ; `PC_FUNCTEST_PROBE_KSEG1=1` shows it, the test header and the FUNCTIONAL comment record it; a script over the asm tree found 134 stores through a literal 0x1F800070 pointer (25 store a word loaded from memory, 91 a register plus a constant, 13 a call result, 5 not traced by a backward walk of at most 40 instructions) and the table that seeds the pointer at the frame flip (six words at `D_800806EC`) holds KSEG0 values only, but the values reaching the other stores were not followed and the row index was not audited, so whether any writer stores a KSEG1 address is unknown). Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_8001DA8C` 29 in main and 544 in overlays (the constant arguments seen at 458 of the 573 sites span 0x1..0x7E8; the rest not audited), `func_8001F5E4` 6 and 2, `func_8002E7A8` 2 (both pass the constant 1, so the zero argument is never used by a caller; the test covers it), `func_80033A28` 4 and 31, `func_8002FA38` 3 (three one-instruction wrappers that fix the table address), `func_80014394` 1; the arguments the others pass were not audited, so no input bound is claimed.

**Not yet tested** (every FUNCTIONAL function but those fifty-three, 142 definitions of the 185 `#ifdef NON_MATCHING` blocks of `src/main` and `src/ovl`,
helpers included; main: `game.c` 16, `game_80014AC0.c` 2, `game_800155A4.c` 4, `game_80017618.c` 21, `game_8001F23C.c` 47, `game_800320B8.c` 14,
`game_80037534.c` 9, `game_8003BE40.c` 4, `game_800485E4.c` 10, `game_80064060.c` 1; overlays: `st00` 7, `st01` 5, `st07` 2). Several have other evidence
(the boot rungs' RAM comparison, `make nonmatching-check`'s smoke), none a per-function equivalence test. List them with
`grep -rn -A3 "^#ifdef NON_MATCHING" src/main src/ovl`. `make pc-san-test` runs `pc_functest` with the other programs (`tools/pc/san_test.py`: exit 0, its own
PASS line, no sanitizer report); a call that leaves `ps1ram` aborts under the sanitizers as it does in the normal build.

## Matching safety

The portable forms must not change PS1 codegen (docs/PLAN.md §2.7, C1 and C6). What proves it, and where:

| What | Proof | Runs |
|---|---|---|
| Real game code written with `PS1_P`/`PS1_A`/the link macros | `make check` (byte-identical rebuild) and `tools/diff.py` MATCH for every function of the touched file | per commit |
| The macro forms themselves, on synthetic snippets | `tests/test_ps1_macro_identity.py`: the real PS1 pipeline (`configure.cc_stages`: cpp, cc1, maspsx, as) at main's settings (`-G32`) and at the overlay/LOGO/loader-file settings (`-G0`; the loader's per-file `-G0` is the same pipeline as the overlays', so they are one compile), per function the bytes, the symbol size and the relocations, read from the ELF files (no disassembler text), plus every allocated data section | `pytest tests` (about a second); skipped, with a reason, when cc1, maspsx, the venv or the MIPS binutils are missing |
| The PC side compiles and follows the rules | `make pc-check` (host compile, the `addr`/`otmask`/`extern-ptr` lint), `make pc` | on demand |

The corpus has three groups of pairs (A through the header macros, B written without them):

* **C1** (`PS1_P`, `PS1_A`): a `u32` field or table entry followed with `PS1_P` against a pointer field or table; a chain
  walk; the loader's two-level table lookup; an address cursor advanced in a loop; `PS1_A` of a table element and of a
  pointer. All identical.
* **C6, classic**: every `libgpu.h` link macro (`getaddr`, `setaddr`, `getlen`, `setlen`, `getcode`, `setcode`, `isendprim`,
  `nextPrim`, `addPrim`, `addPrims`, `catPrim`, `termPrim`), a link into an ordering table that is a member of a struct, and a
  walk to the end marker, against the Psy-Q expansion written out by hand (a `P_TAG` bitfield access). All identical.
* **Initialisers and attributes** (round 2): every `set*` initialiser (`setPolyF3` … `setPolyGT4`, `setLineF2` … `setLineG4`,
  `setSprt*`, `setTile*`), `setSemiTrans`, `setShadeTex`, `setRGB0..3`, `setXY0/2/3/4`, `setUV0/3/4`, `setXYWH`, `setUVWH`,
  `setWH`, `setRECT`, `getTPage`, `getClut`, `setTPage`, `setClut` against the hand-written spelling a decompiled function
  has (the member stores, the shifts of the attribute word): all identical. The m2c mask form of the length store
  (`*(u32 *)p = (*(u32 *)p & 0xFFFFFF) | (n << 24)`) is **not** what cc1 makes of the initialisers, for the three tried
  (`setPolyFT4`, `setSprt`, `setTile`), exactly as for `setlen`; pinned the same way (`SET_MASK_DIFFERS`).
* **C6, mask**: the same against the form m2c writes (`(w & 0xFF000000) | (v & 0xFFFFFF)`). Identical for `getaddr`, `setaddr`,
  `getlen`, `getcode`, `setcode`, `isendprim`, `nextPrim`, `catPrim` and the walk; **not** for `setlen` (cc1 stores the byte,
  the mask form reads and rewrites the word), `termPrim` (one `or` against an `and` plus `or`), `addPrim`/`addPrims` (the same
  code with the two constants in swapped registers) and the member form of `addPrim`. A function decompiled with masks is
  therefore converted to the macros only when `diff.py` says MATCH, never by search and replace. The test pins this finding: the
  differing pairs must keep differing, so if cc1 or a header ever changes one, it fails and this list gets updated.

The comparison is byte identity per function, read from the ELF objects directly (`Elf` and `functions` in the test): the
bytes a function symbol covers, the symbol's size, its relocations (offset in the function, type, symbol), any `.text` bytes
no function covers, and each allocated data section. Nothing is normalised and no `objdump` text is compared (it only
appears in a failure message), because `objdump -d` hides zero runs as `...` and has no symbol sizes. Controls: one pair
(`addPrim`'s two steps in the other order) must be reported as different, so a comparator that says "same" for everything
cannot pass; and three small hand-assembled object pairs prove that zero padding moved between two functions (same total
size), a symbol size change alone, and a changed relocation symbol over identical bytes are each reported. To cover a new macro, add a row to `LINK` in the test (name, return type, parameters, macro body,
classic body, mask body), or a row to `SET` for an initialiser or attribute macro (macro body, hand-written body); a macro
that `libgpu.h` defines and no row uses fails the coverage test. A new `PS1_P`/`PS1_A` shape
is a `Pair` in `P_PAIRS`. The snippets are synthetic C; they live under `tests/`, outside the literal lint of `make pc-check`.

Real code converted so far (M6 task 4): the loader's two EXE address tables (`Cd_enqueue_4_id`, `func_8001D648`; `D_80088F9C`,
`D_80088EF8`) and the `D_80089EAC` table (`func_80037604`) are `u32` tables followed with `PS1_P`: C1, because they are
initialised data in the EXE that is only read. `func_8005E9F8` is the first function that builds an ordering-table link
(`addPrim`). Not converted, on purpose: pointers the game creates and moves at run time stay pointers (C2/C8, acknowledged in
`config/pc_lint_acknowledged.yaml`): the record-stack cursor `D_80098A80`, the slot `D_800AD15C` that holds a computed
pointer into `D_800821F8`, and the read-destination cursor `D_800987A4` (advanced by the read callbacks; the only enqueuer
of a destination, `Cd_enqueue_1`, has no caller in the code, so no disc/EXE origin is known), besides `Cd_cur_request`,
`Cd_request_tail`, `D_80087670` and `D_80098938`.
