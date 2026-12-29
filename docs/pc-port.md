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
make pc         # configure_pc.py -> build/pc/build.ninja, then `nice -n 19 ninja -j16` (SDL3 first time: minutes)
make pc-test    # make pc, then build/pc/pc_selftest, pc_gputest, pc_gpusoft, pc_gtetest and pc_cdtest (one summary line each: `pc-selftest: PASS (N checks; ...)`,
                # `pc-gputest: PASS (N checks; ...)`, `pc-gpusoft: PASS (N checks)` after a `pc-gpusoft: scene VRAM hash 0x...` line, `pc-gtetest: ...`,
                # `pc-cdtest: PASS (N checks; ...)`; exit 0/1); since task 10 also `pc_xatest`, `pc_xaplay --dummy`, `pc_padtest` and `pc_padinput` ("Clock and pad"), and since task 11 `pc_datatest` (`pc-datatest: PASS (N checks)`; `docs/pc-data-model.md`, "The C walk and the chunk-load test"), since M7 `pc_threadtest` (`pc-threadtest: PASS (N checks; ...)`; "Kernel and events") and `pc_libgtetest` (`pc-libgtetest: PASS (N checks)`; "libgte set-up and libsys") and `pc_sndtest` (`pc-sndtest: PASS (N checks)`; "libsnd/libspu stubs") and `pc_sputest` (`pc-sputest: PASS (N checks)`; "Software SPU (D9)") and `pc_videotest` (`pc-videotest: PASS (N checks; ...)`; "Video") and `pc_functest` (`pc-functest: PASS (N checks, M function(s))`; "FUNCTIONAL equivalence tests")
make pc-game DUMP="300 600"  # also writes the display area at those vblanks as build/pc/frames/vblank<N>.png ("Video"); `pc_game --window` (by hand) opens the SDL3 window
make pc-cd      # M6 exit test 3 (needs make extract and make): ROCK_NEO.EXE through the CD HLE ("CD layer"); last line `pc-cd: PASS (...)`
make pc-data    # M6 exit test 6 (needs make extract and make): archives read from the disc image, chunks loaded into ps1ram, C walks equal datawalk.py (`docs/pc-data-model.md`, "The C walk and the chunk-load test"); last line `pc-data: PASS (...)`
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
libgpu/libcd/otmap probes are left out: they need `make redux` (30-60 min of build). The cost is the first SDL3 build (minutes, 16 jobs). Parallelism is capped at 16 jobs (`tools/pc/jobs.py`) under `nice -n 19` on
purpose: a big parallel build once froze this machine (31 GiB of RAM then, so the cap was 3; 12 from 62 GiB, 2026-10-09; 16 since 2026-10-22, the new 16-core CPU, one job per physical core). `ninja -f build/pc/build.ninja libs` builds the archives and the
symbol file without SDL3 (and without a self-test program). `rm -rf build/pc` starts over (SDL3 included: rebuilding it
is slow, so remove `build/pc/obj` and the archives instead to keep it).

Tests that need neither SDL3 nor a built tree: `tests/test_gen_syms.py`, `tests/test_configure_pc.py`,
`tests/test_pc_runtime.py`, `tests/test_pc_gpu.py`, `tests/test_pc_gpusoft.py`, `tests/test_cd_check.py`, `tests/test_san_test.py` and `tests/test_data_check.py` (the last compares the C walks with the Python on synthetic archives and needs `pc_datatest`/`pc_datacheck` built, else skips those; host gcc only; the last two build the GPU
test and the software-GPU test from the sources, also under ASan/UBSan; `test_pc_gpu.py` checks the macro bodies as
preprocessed text).

## M6 exit review

The eight exit tests of M6 (`.team/m6-design-r3-report.md` §F.4, `docs/PLAN.md` M6 row), run on `429e228` on 2026-10-02 (M6 task 13). **All eight pass.** **M6 closed on 2026-10-18** at gate D4′,
after the user's two checks (the human listen and the real controller, below; both 2026-10-17) and a `tools/ci_local.sh --pc` PASS on `46d7d492` (14 stages, 1,440 s). Wall times are for a warm tree
(SDL3 and the PC objects already built); every command ran under `nice -n 10`. Facts that live elsewhere in this file are linked, not repeated.

| # | Criterion (§F.4) | Command, last line, exit, time | What it proves | What it leaves open |
|---|---|---|---|---|
| 1 | A TIM-textured polygon from an ordering table built with the PC libgpu macros, drawn through `gpu_classic` → `gpu_soft`; VRAM equals a Redux reference | `make pc-test` (the `pc_gpusoft` run): `pc-gpusoft: PASS (5061 checks)`, hash `0x4dd49c95`, 0, 6 s. `make pc-vram`: `pc-vram: 98 scenes, 44 match, 54 acknowledged, 0 unexpected (Redux 6a5223a1 -interpreter -softgpu)`, 0, 59 s (task gpusat1, two R15 probes added: `100 scenes, 46 match, 54 acknowledged, 0 unexpected`) | The exit scene (`test_tim_scene`, "Software GPU"): a `POLY_FT4` from `setPolyFT4`/`setXY4`/`setUV4`/`getTPage`/`getClut`, a `TILE` and a `DR_MODE` linked with `addPrim` into a `ClearOTagR` table, `DrawOTag`, every pixel of the 80 × 64 area hand-derived; run once with table, primitives and TIM in `ps1ram` and once in `PRIM_BUF` buffers: equal VRAM hashes. Redux replays the same GP0/GP1 words and `ot-scene` and `tim-scene` are both `MATCH` | The TIM is synthetic (built in the test), not a disc texture. Redux is fed the **GP0 word stream through its ports**, not the linked list: it proves the rasterizer, not the OT walk (that is the hand-derived pixels and `pc_gputest`; the original `DrawOTag`/DMA is measured separately, "libgpu HLE"). 54 of 98 scenes are ACK, not MATCH: **35** because Redux contradicts a stated psx-spx rule (R1, R2, R3, R5, R7, R8, R11, R12, R13: fill and transfer wrap and size masks, mask on transfers, line and textured dither, line end pixels, rectangle flips; `config/pc_vram_acknowledged.yaml` gives each psx-spx statement) and **19** (R9, two with R10) because the copied 16.16 gradient fit is inexact: one 5-bit step or one texel off at ties, 2,543 pixels in all, **a deviation of ours with no psx-spx reason** (psx-spx gives no algorithm; the rule is copied from Redux where psx-spx is silent: `docs/pc-redux.md`, "What was applied"). Neither renderer is hardware |
| 2 | GTE results equal PCSX-Redux vectors | `make pc-gte`: `pc-gte: 60001 vectors, 58201 match, 1800 acknowledged, 0 unexpected (Redux 6a5223a1 -interpreter)`, 0, 43 s | All 64 registers before and after, and what each operation returns, over 11.7 million operations: every documented command with sf/lm, all 256 MVMVA words, the 28 command words the game uses, boundary-biased inputs, register round trips, FIFOs, FLAG | One class is acknowledged (1800 vectors, "UNNAMED op:cmd"): for the 42 unnamed command numbers Redux raises a ReservedInstruction exception and the PC GTE does nothing (all registers agree); psx-spx is silent, so the reason is "the game uses none of them" (measured: 28 words, 262 sites), not a statement. Equal to Redux is not equal to hardware. No game function drives the GTE yet |
| 3 | `ROCK_NEO.EXE` read by LBA, SHA-1 right, copied into `ps1ram`, two `D_` symbols read the expected bytes | `make pc-cd`: `pc-cd: PASS (2 image(s), ROCK_NEO.EXE at LBA 172, SHA-1 per config/disc.us.yaml, 2 symbols, wrong LBA and wrong SHA-1 fail)`, 0, 2 s | The EXE found through the ISO 9660 directory and read with the game's own libcd call pattern over the drive model, on the original and on the rebuilt image; its 823,296-byte text segment at `ps1ram+0x10000`; two symbols reached through `syms.ld` equal bytes taken from the extracted EXE at run time; the two negative runs fail | The CD model is psx-spx-first with seven kept differences from Redux ("CD layer", "Assumptions"); no game code runs on it yet. Nothing here reads a stage overlay or a second EXE |
| 4 | An XA file decoded by the C decoder equals the Python reference; a human listen | `make pc-xa`: `pc-xa: PASS (2 image(s), XA1812E.XA at LBA 52979 (672 sectors), 40 streams, 1975680 samples sample-exact equal, a wrong filter and a history reset make the comparison fail)`, 0, 6 s (40 = 20 streams on each of the two images) | Every (file, channel) of `XA1812E.XA`, through the CD layer driven like the game, equals `xa_ref.py` sample for sample; two negative references differ in every stream | The reference is our own second reading of psx-spx (the same project, not Redux: Lua cannot capture the SPU's input). **The human listen passed (user check 1, 2026-10-17):** all 20 WAVs of `disks-us-MML` played with `paplay` on the user's headset, clear, at normal pitch and speed, no crackle, hiss bursts or clicks; and the streams through `pc_xaplay --listen` (the CD layer, the decoder, CdMix and SDL3) each printed PASS and sounded as good. CdMix, timing against the frame clock and the other XA files are not covered |
| 5 | The pad read through `pad.c` into the PS1-layout buffer | `make pc-test`: `pc-padtest: PASS (351 checks; synthetic image of 60 sectors)`, `pc-padinput: PASS (410 checks; SDL 3, dummy video driver, virtual gamepad)`, 0, with the rest of `make pc-test` | Every pad bit, the measured buffer bytes, buffer lengths, vblank timing, SDL key events and a virtual gamepad into port 1's four bytes, chords, dead zone, unplug, multi-pad OR | The buffers the tests pass to `InitPAD` are the test's own host arrays, **not `ps1ram` objects** (a game `D_` buffer is a host address through `syms.ld`, so the call is the same, but this is not exercised). The pad bytes are 4-byte data, with no pointers, so "PS1 layout" is the byte values only. **The real-input check passed (user check 2, 2026-10-17):** `pc_padinput --interactive --timeout 300` on X11 with 1 gamepad open; the user pressed all 16 buttons on the keyboard and on the controller (one pass each; both registered), each set exactly its own bit (`b2`: SELECT 0, START 3, UP 4, RIGHT 5, DOWN 6, LEFT 7; `b3`: L2 0, R2 1, L1 2, R1 3, TRIANGLE 4, CIRCLE 5, CROSS 6, SQUARE 7), ID bytes `00 41`, every release back to `FF FF`. Chords were not pressed in that run (the headless test covers them). Analog and DualShock modes are out of scope |
| 6 | One stage archive's chunks loaded verbatim; the C walk with `PS1_P` over IDX/EBD visits the same nodes as the Python reference | `make pc-data`: `pc-data: PASS (2 image(s), ST02.BIN, 157 archives / 173 walks with --all (all-fnv1a32 0x5F5FB992) and all 205 archives / 388 walks with all seven walks ...)`, 0, 9 s | `ST02.BIN` (IDX, EBD, HED, STG, MDT) and all 205 archives, from both images through the CD HLE; all 568 type-0 chunks across the 205 archives equal the extracted archive (kind, address, size, SHA-1) and sit in `ps1ram` at their load addresses (the other chunk types are stepped over: their loading and dispatch, e.g. to the GPU or SPU, are outside this test's evidence; `docs/pc-data-model.md`, "The C walk and the chunk-load test", the loader paragraph); the C walks (seven formats, every pointer followed with `PS1_P` over `include/stagedata.h` records) equal `datawalk.py` line for line (counts and checksums); planted bad pointers, a wrong translation and a wrong checksum are caught | The Python and the C walks are one author's reading of the formats: equal node sets are a reproduction contract, not proof that a visited word is a pointer (`docs/pc-data-model.md`, "The walk tool and the checksum"). No game function consumes the data through `PS1_P` yet; R4 (callbacks in disc data) is open; the formats beyond the seven walks are not walked (`docs/pc-data-model.md`, "Open (not blocking)") |
| 7 | `make pc-check` green on all `src/main`; `make check` still green | `make pc-check`: `pc-check: 58 files compile clean, lint: 9 sites acknowledged` (historical, M6; m7-a110: `lint: 3 sites acknowledged`), 0, 4 s; `make check`: `make check: shift census: 5,829 main-range reference site(s) in 90 object(s) all acknowledged (abs-sym 5,009, word 810, lui 9, jump 1)` after `all 251 files byte-identical`, the `-G` tripwire and the disc check, 0, 12 s | Every PC-built source compiles on the host as 64-bit with `-Werror` on pointer/int casts; the lint holds; the PS1 side is byte-identical | `pc-check` is `-fsyntax-only` (the real compile is `make pc`'s `libgame.a`, whose game objects are the 165 of main's 1,147 functions that are C so far); *historical (M6):* 9 acknowledged sites incl. 7 pointer-bearing `extern`s. **Now (m7-a110): 3 acknowledged sites** (`addr` 1, `otmask` 1, `extern-ptr` 1: only `Actor_pose_stack_top` is left under `extern-ptr`). Six of the seven were not objects needing native definitions but PS1-layout address words (`Cd_cur_request`, `Cd_request_tail`, `Cd_dispatch_routines` (a code-address table), `Cd_read_dest`, `Sound_queue_tail`, `Sound_reverb_preset_address`): an 8-byte host pointer over a 4-byte PS1 slot corrupted the neighbouring word (the cause of the phantom sound command that stopped the PC at `Sound_command_start_sep`). They are now `u32` fields followed with `PS1_P` / `PS1_FN` and written with `PS1_A` / `PS1_FN_ADDR` (C1), byte-identical on the PS1 (`make check`); `config/pc_native_data.yaml` is still empty |
| 8 | The test programs and the game on the scripted path clean under ASan+UBSan | `make pc-san-test`: `pc-san: PASS (22 programs, 12 negative controls, ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1, disc checks ran, 107 s)`, 0, 110 s (m7-sangame r2; the M6 run was 14 programs, 11 controls, 28 s) | 12 controls (`pc_santest`): 11 each stop with their report, `none` must pass; every `make pc-test` program, the GTE replay (output equal to the normal build's), `pc-cd`/`pc-xa`/`pc-data`/`pc-gtelib` on the sanitized programs and `pc_game` through `game_run.py` (scratch card) on the scripted path (`--press cd:9+400 START --press cd:9+700 CROSS --frames 9000`: stop at `st00:Stg_tile_trigger_wait`, both presses down, no sanitizer text in output or log) are clean: 22 programs in all | Game code is checked only where the scripted path runs it: the user path (`... START` at `pass:4400`, 3 s more, same code up to the stage load) was run by hand, not in the test, and nothing past the first `pc_missing_*` stop runs, so every function behind it is unchecked until the stop moves. SDL3 is not instrumented; `ps1ram` is one array, so an overrun from one disc chunk into a neighbour inside it is not an ASan finding; UBSan `object-size` sees only the declared extent of a symbol ("Sanitizers") |

Also run: **`make smoke`** (the PS1 side, boot to the first stage on the rebuilt disc): `smoke: PASS build/us/MML.cue (title @f1805, menu @f2316, stage @f2368, live 450 frames, longest gap between game frames 14)`, 0, 54 s.
**`tools/ci_local.sh --pc`** on `429e228` (clean worktree: setup, tools, extract, make, check, hygiene, `pc-check`, `pc-test`, `pc-san-test`, `pc-cd`, `pc-xa`, `pc-data`, clean tree): `ci_local: 429e228: PASS (setup, tools, extract, build, check, hygiene, pc-check, pc-test, pc-san-test, pc-cd, pc-xa, pc-data, clean tree) in 269s, worktree removed`, 0 (the last PASS before this was on `7460e0d`).
The closing run (the user, 2026-10-18) on `46d7d492`: `ci_local: 46d7d492: PASS (setup, tools, extract, build, check, hygiene, pc-check, pc-test, pc-san-test, pc-cd, pc-xa, pc-data, pc-gtelib, clean tree) in 1440s, worktree removed` (pc-test 510 s, pc-san-test 646 s; worktree 3,045 MB).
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

| Pending release click-through | What to check |
| --- | --- |
| PC launcher | Open `build/pc/pc_game` from a desktop. Pick your US CHD, CUE or PBP with the native picker, visit all pages with keyboard and a real controller, change one setting and quit. Reopen and confirm it was discarded. Change it again, select Start and verify the game opens and the setting persists. Try holding Shift with Skip enabled. Startup Shift may go undetected without a focused window, as expected on Wayland. |

**Carried into M7** (none blocks the D4′ decision; each has its detail where it is described):
- **The CD fidelity rule.** The CD layer applies the same hybrid rule as the GPU and GTE (psx-spx first, Redux only where psx-spx is silent, seven differences kept and listed) by default and by no recorded ruling of its own; the user may want to confirm it ("CD layer", "Assumptions [A] that are left, and psx-spx rules kept against Redux").
- **GTE unnamed commands** are no-ops (Redux raises an exception); the game uses none of the 42 numbers, so this matters only if a future caller does ("GTE", `config/pc_gte_acknowledged.yaml`).
- **GPU R14 and R8.** R14 (vertex plus drawing offset wrapped to 11 bits) is copied from Redux where psx-spx is silent, R8 (a slanted line's last pixel at the area's right/bottom) keeps psx-spx against Redux; neither is confirmed on hardware (`docs/pc-redux.md`, "What Redux does", R8/R14), and R9's inexact fit is the same kind of open item.
- **D9, sound.** In the boot smoke the game calls 16 distinct libsnd/libspu entry points during boot, 21 by the title screen and the New Game menu and 23 by the first stage's opening (an Exec-breakpoint run on the rebuilt disc, 1,200 live frames); none has an HLE. Silent stubs are an unvalidated assumption, not a finding: some calls are result-bearing (`SsVabOpenHeadSticky`'s result is stored by `Cd_state_read_chunks`, `SpuGetKeyStatus`'s is branched on by `func_8001A834`), so each consumer's contract must be read or probed first. Decided after the title boots (`docs/PLAN.md`).
- **R4, callbacks in disc data.** No typed field names a function entry; the other representations are not scanned and no consumer was read (`docs/pc-data-model.md`, "Callbacks and resident targets"). Callbacks that runtime code stores into main objects are open too.
- The 7 pointer-bearing `extern`s above, the `PC_HOOK(idle)` that ends the main loop's spin on `Frame_vsync_count` ("Clock and pad"), and the kernel threads the game uses (`OpenTh`, `ChangeTh`, `CloseTh`; no HLE yet).

## What is in `build/pc/`

| Path | What |
|---|---|
| `build.ninja` | `tools/pc/configure_pc.py`'s output (own generator, apart from `configure.py`) |
| `obj/<src path>.o` | one object per PC-built `src/**/*.c` (LOGO's is not built) |
| `libgame.a` | the game objects (`src/main`, `src/ovl`): an archive, so an object enters a link only when something references it |
| `libpcrt.a` | the runtime, `src/pc/**` except the test programs' directories: `runtime/ps1ram.c`, `runtime/clock.c`, `runtime/pad.c`, `gpu/`, `gte/`, `cd/` (image reader, drive model, ISO 9660 walk, SHA-1, XA), `data/` (the chunk loader and the data walks), `psyq/libgpu.c`, `psyq/libcd.c`, `psyq/libetc.c`, `psyq/libapi.c`, `psyq/libkernel.c`, `psyq/libgte.c`, `psyq/libsys.c`, `card/` (the image core and the operation model), `psyq/libcard.c` (the memory-card BIOS calls) |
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

Compiler: host `gcc -m64 -std=gnu17 -O2 -g -DVERSION_PC -DNON_MATCHING -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie
-fcommon -fdata-sections -ffunction-sections` plus, for a game source, the preprocessor flags of its unit
(`config/compilers.yaml`, derived by `pc_check.gcc_flags`: `-Iinclude`, `VERSION_US` replaced by `VERSION_PC`,
`-undef`/`-nostdinc` dropped). Warnings: game sources `-Wall` minus the unused-variable family, with the two cast warnings
(`-Wint-to-pointer-cast`, `-Wpointer-to-int-cast`) as errors; the runtime (`-Iinclude -Isrc/pc/runtime -Isrc/pc/gpu`) and the two test programs `-Wall -Wextra -Werror`.
`-std=gnu17` is gcc 13's default, pinned since gcc 15 (Ubuntu 26.04) defaults to C23, where `f()` means no parameters and old-style definitions (used on purpose, e.g. `Actor_probe_player_direction`) are gone (2026-11-01).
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
configure otherwise fails on the missing XTEST package). libdecor is required on a desktop build (m7-reldecor1,
2026-12-05): on GNOME/Wayland the window's title bar exists only through libdecor (the compositor draws no server-side
decorations), and SDL's configure step drops libdecor without an error when `libdecor-0-dev` is missing, which is how the
1.0 candidate e0caf90bed (built in the MJS image, which lacked the package) lost its title bar. `build_sdl3.py` passes
`SDL_WAYLAND_LIBDECOR=ON` and `SDL_WAYLAND_LIBDECOR_SHARED=ON` and stops (exit 3) unless the configure summary reads
`(Wanted: ON): ON` for both (the CMake cache keeps an ON option even when the package is missing, so only the summary
counts); the headless farm build and the Windows build skip it. `tools/pc/dist.py` refuses a Linux release program whose
`.note.dlopen` lacks `libdecor-0.so.0`. libusb is required the same way (m7-rellibusb1, 2026-12-06): SDL's HIDAPI joystick
drivers reach some USB pads only through libusb, and the 1.0 release (built in the MJS image without `libusb-1.0-0-dev`) had
`SDL_HIDAPI_LIBUSB (Wanted: ON): OFF`; `build_sdl3.py` passes `SDL_HIDAPI_LIBUSB=ON` and `SDL_HIDAPI_LIBUSB_SHARED=ON` and
stops (exit 3) unless the summary reads ON for both, and `dist.py` refuses a program whose notes lack `libusb-1.0.so.0`.
Enabled here (3.4.16, configure log):

| | |
|---|---|
| Video | `dummy`, `offscreen`, `x11`, `wayland` (with libdecor), `kmsdrm` (x11, wayland, libdecor and kmsdrm load their libraries dynamically) |
| Audio | `alsa`, `pulseaudio`, `sndio` (all dynamic), `disk`, `dummy` (no PipeWire, no JACK) |
| Joystick | `hidapi` (with libusb, dynamic), `linux`, `virtual` |
| Camera | `v4l2`, `dummy` |
| Graphics | OpenGL, OpenGL ES, Vulkan |

Optional, not needed: `sudo apt install libpipewire-0.3-dev libxtst-dev` (simulated: 3 new packages, 0 removed, amd64 only)
would allow a native PipeWire audio backend and XTest input injection; the Pulse and ALSA backends work without them.
No i386 package is used. `build_sdl3.py` touches the install's declared outputs after `cmake --install` (which keeps the
source headers' old mtimes), so a second `make pc` is a ninja no-op.

## Launcher

The normal `pc_game` build includes the SDL3 and Dear ImGui launcher. Its C entry point
takes a caller-owned `PcUserConfig`, checks the disc image read-only and writes the config
on Start before returning control to the game. See [Launcher](playing.md#launcher) for
entry rules, pages and controls.

The normal and ASan/UBSan builds share the static SDL3 install. In each tree,
`libimgui.a` contains the ImGui core and SDL3 backends. `pc_game` and
`pc_launcher_demo` link the C++ runtime statically. The demo uses a dedicated test
build of the launcher to drive input and supply an invented disc fixture. The
production game uses the real fingerprint check for every selected image.

`make pc-launcher-test` checks both builds under dummy video. The test covers
settings round trips, invalid disc gating, picker fallback, key and button capture,
keyboard and gamepad navigation, and Quit. The release check also compares
`build/pc/LICENSE.imgui.txt` with the upstream MIT notice.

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
offset from `g_arena`) and that `ps1ram` is at its start. A 4096-byte guard page precedes `g_arena`: no `.bss` object may
end right at `ps1ram`, or a pointer one past it would be `ps1ram[0]` and `ps1_from_host` could not tell the two apart
(GNU ld 2.46 placed `g_scratch` there, 2026-11-01). Both sections are NOBITS (`@nobits` from the compiler on), so
the 2 MiB take no file space. `PS1_ARENA_OFF(p)` (`ps1_arena_off`) is a pointer's offset, fatal outside the arena.
`PRIM_BUF` is defined on the PC side only.

## Address translation

`include/ps1ptr.h` declares, `src/pc/runtime/ps1ram.c` defines, `ps1_to_host(u32)` and `ps1_from_host(const void *)`;
`PS1_P(T, v)`, `PS1_A(p)` and `MEMMAP_PTR(addr)` call them on `VERSION_PC`. The constants are in `include/memmap.h`
(`PS1_RAM_SIZE`, `PS1_KSEG0_BASE`, `PS1_KSEG1_BASE`, `PS1_KUSEG_BASE`, `PS1_SCRATCH_BASE`, `PS1_SCRATCH_SIZE`).

| PS1 address | `ps1_to_host` gives |
|---|---|
| 0 | `NULL` (and `NULL` gives 0) |
| KSEG0 0x80000000-0x807FFFFF | `ps1ram + (addr & 0x1FFFFF)`: the 2 MB and its three mirrors up to 8 MB (`PS1_RAM_MIRROR_SIZE`) |
| KSEG1 0xA0000000-0xA07FFFFF | the same byte of `ps1ram` (the uncached view of the same RAM, mirrors included) |
| 0x1F800000-0x1F801FFF | `g_scratch + (addr - 0x1F800000)` |
| anything else, including KUSEG 0x00000000-0x001FFFFF and 0x80800000 / 0xA0800000 on | **fatal**: a message naming the value, then `abort()` |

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
- **`PS1_P_LOW` accepts KUSEG RAM** (0x00000000-0x001FFFFF, m7-stagefam6 r2): it is the accessor for an address the original follows
  without a null test, and such a 0 is stepped like any other (the sequence cursors of st00 `func_8010C6B8`/`func_8010D9A8`/`func_8010E6E0`
  and st02 `func_80102ADC` go from 0 to 4 on a match), so the whole low mirror is the bottom of the image there. `PS1_P` still aborts on it.
  The st18 steppers `Stg_step_slot5_vertex_scripts` / `Stg_step_slot6_vertex_scripts` read their 0 cursors the same way (m7-stagefix2: on Redux the halfword at address 2
  is 0 for the first 245 frames of area 0; eight more MATCHING copies in st07, st15, st1b and st1e still use `PS1_P`, `docs/pc-stagecards.md`).
- **The RAM mirrors through the first 8 MB are accepted** (m7-gpures2, sanplay1's R14). psx-spx, "Memory Map": "2MB RAM can be
  mirrored to the first 8MB (strangely, enabled by default)" (the size "can be configured by software", psx-spx "Memory Control"). So 0x80200000-0x807FFFFF and
  0xA0200000-0xA07FFFFF are the same bytes as 0x80000000 + (addr & 0x1FFFFF); the way back is the first KSEG0 copy. Only an address
  that reaches `ps1_to_host` is mirrored: a host pointer stepped past the image (`PS1_P(u8, p)[1]` at `p` = 0x801FFFFF) is still
  past the image, which ASan reports. 8 MB on is fatal (`pc_selftest`, `tests/test_pc_runtime.py`).
- **End addresses are fatal** (0x80800000, 0x1F802000, one past the last mirror or the scratchpad): an end bound is compared as an
  integer, not translated. `ps1_from_host` of one-past-the-end of the image (`ps1ram + 0x200000`) is fatal too: it would be ambiguous
  with the start of the next object.
- **The scratchpad is 0x2000 bytes**, not 1 KiB: literals up to 0x1D80 occur in the game (docs/PLAN.md §2.7). The
  hardware registers at 0x1F801000 are not modelled; an access is a scratchpad access here.
- A test hook (`ps1_set_fatal_hook`, `src/pc/runtime/runtime.h`) lets a test catch the error instead of aborting; game code
  never includes that header.

C5 applies to the runtime too: it names no literal PS1 address, only the `memmap.h` constants.

## PS1 operations

`include/ps1ops.h` holds operations whose C meaning differs from the R3000's. They cost no PS1 byte: on the PS1 each one is the plain
C the game was written with (cc1 identity pairs in `tests/test_ps1_macro_identity.py`).

- `PS1_SLLV(x, n)`: a left shift whose count comes from data. The R3000's `sllv` uses only the low 5 bits of the count. In C a count
  of 32 or more (or a negative one) is undefined, so the host compiler may assume it never happens. PS1: `(x) << (n)`; PC: `(x) << ((n) & 31)`.
  The user's ruling of 2026-11-01 allows it in MATCHING code (`docs/lane-rules-promotion.md` [M7]); first use: st06 `func_80120968`, a bit picked by
  a byte count from a child record.
- `PS1_SP_BELOW(limit)`: 1 when the stack pointer is below `limit` (unsigned), the one `sltu` of main `Stack_test_below_limit`. PS1: a volatile
  inline-asm `sltu` (a register-variable `$sp` lets cc1 move the compare into the delay slot); PC: 0, "not below", since the game runs
  on the host's stack, which no PS1 address limits. Inline asm under the user's ruling of 2026-11-07, for this function only.
- `PS1_BREAK(hi, lo)`: the R3000 `break` trap (main `Cpu_break_1_6`, `break 1, 6`). PS1: the instruction word through `.word` (maspsx
  rejects the two-field spelling); PC: `PC_HOOK(break_trap)`, which stops the program through `ps1_fatal`, never silently. Same ruling,
  this function only. Under PERMUTER and M2CTX both macros are calls of declared, never defined functions, as in `include/gte.h`.

## Data model

Moved to `docs/pc-data-model.md` (heading `## Data model`; the address-like-word study, classification, D10 treatment per target kind, the walk tool).

## The self-test

`build/pc/pc_selftest` (`src/pc/selftest/selftest.c`) checks: the round trips and range errors of both translation
functions (the error path through the hook, and the default `abort()` in a forked child with the message on stderr); that
`Game_stage` and `D_800C3560` (two symbols from `syms.ld`) are at `ps1ram` plus their PS1 offset and `PS1_P`/`PS1_A`
agree with them; that a `PRIM_BUF` lands in the arena behind `ps1ram` and the arena is within 16 MiB; and that SDL3 is
linked and `SDL_Init` works headless (SDL's `dummy` video and audio drivers, no window). The test program must not define
a game data symbol (it is not an input of `gen_syms.py`).

## Sanitizers

M6 exit criterion: every test and check program is clean under ASan+UBSan (r3 section D (4)). `make pc-san` builds them in their own tree,
`make pc-san-test` runs them (`tools/pc/san_test.py`; ~410 s after the build, measured 2026-10-17: `pc_functest` 354 s, its 234 functions at 12 processes at once; before m7-sanpar it was one serial process, measured on the same machine and sources at ~630 s for `pc_functest` (686 s for the whole `san_test.py`) and cut short by the first finding, so the functions after it went unchecked (a serial run to the end would take ~1,040 s: a separate figure, not the comparison); the rest ~56 s, the longest `pc_libgtetest` ~10 s and the GTE replay stream ~13 s; the sanitized tree builds in minutes after a header change, ~6 s when nothing changed).

**Flags** (`configure_pc.py --sanitize`, default build dir `build/pc-san`; the unit's flags are otherwise those of `build/pc`):
compile `-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -U_FORTIFY_SOURCE`, link
`-fsanitize=address,undefined -fno-sanitize-recover=undefined`, still `-O2 -g`. A UBSan report stops the program (nonzero exit); leak
detection is on (`ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1`, `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`,
set by `san_test.py`; an existing value wins). Choices, each measured:

- **libchdr is instrumented without recover, one shift check off in one file** (m7-chdsan1): `tools/pc/build_libchdr.py --sanitize` builds the
  pinned `tools/libchdr` with `-fsanitize=address,undefined -fno-sanitize-recover=undefined`, like our own objects (whose flags above come from
  `configure_pc.SAN_FLAGS` on every game and `src/pc` object). A known upstream finding is exempted, not patched: `libchdr_bitstream.c:55`,
  `bitstream->buffer |= bitstream->read[bitstream->doffset] << (24 - bitstream->bits);` shifts a `uint8_t`, which C promotes to `int`, left by 24
  when `bits` is 0, so any byte from 0x80 up does not fit in an `int` (UBSan `shift-base`: "left shift of 165 by 24 places cannot be represented
  in type 'int'"; gcc computes the intended `uint32_t` bits). The submodule stays unedited (pinned upstream, `docs/legal.md`), so
  `tools/pc/libchdr_san.cmake`, included into libchdr's `project()` (`CMAKE_PROJECT_chdr_INCLUDE`), sets `-fno-sanitize=shift-base` on that one
  source file; every other check stays on in it and in the rest of libchdr. Step 5's CHD run proves no other report fires on the path.
- **SDL3 is not instrumented and not rebuilt**: the sanitizer tree links `build/pc/sdl3/install` (its ninja file carries the same SDL3 edge
  pointing there, so `make pc-san` builds it when `make pc` has not).
- **`-fno-common` for the runtime and the test programs** (the game objects keep `-fcommon`, the PS1 compilers' model): ASan does not
  instrument a common symbol, and `g_scratch` is a tentative definition; without it an overrun of the scratchpad is not reported.
- **`-U_FORTIFY_SOURCE`**: Ubuntu's default fortify answers a `memset` overrun with `__memset_chk` before ASan's interceptors see it (a heap overrun
  went unreported); the two do not combine.
- **Alignment is checked** (`-fno-sanitize=alignment` of r3 is not used): no program fires it today, game code included (`pc_game`, step 5). r3 expected m2c-style type-punning. When a PS1-layout access trips the check, that is a finding to look at (an unaligned access is an x86-only accident, a bug on nothing else);
  decide per finding, then, whether a layout fix or a narrow exemption is right.
- **`ps1ram` is not instrumented** (it has an explicit section attribute; measured: an overrun past its end is a plain SEGV, or lands in `.psxprim`, never an ASan
  report). An overrun inside the arena is caught only by `ps1_to_host`'s range checks, the walkers' own checks and the loader's.
- **The game objects are compiled instrumented and `pc_game` runs under them** (M7 task `m7-sangame`; step 5 below): game C is now checked at run time. The
  UBSan `object-size` check compares every access with the extent of the *declared* object, so a game file that declares a one-byte symbol and then
  reads or writes a record through a cast (m2c-style, `*(s32 *)&D_800C1B10`, `(FadeCtl *)&Fade_ctl`) is reported even though the storage is `ps1ram` and
  fine. That is not an artefact to suppress but a declaration that is too small: the fix is to declare the record (`extern GameRec D_800C1B10;`) or, where
  the extent is unknown, an incomplete array (`extern u8 X[];`, which the codebase already uses so that a symbol keeps absolute addressing). It changes
  no PS1 code: `make check` is the proof. `-fno-sanitize=object-size` is deliberately **not** set.

**What `san_test.py` runs** (one line per program, last line `pc-san: PASS (...)` / `pc-san: FAIL (...)`; exit 0 / 1 / 2 a tree not built):

1. 12 **negative controls** (`pc_santest CONTROL`, `src/pc/santest/`, built only here): `none` must pass; a heap, a stack, a global and a scratchpad overrun
   and a heap use after free (ASan), a leak (LeakSanitizer), an out-of-bounds index, a shift by the type's width, a division by zero a misaligned load
   (UBSan) and an overrun inside a coroutine (ASan) must each stop with the report they name. A tree that finds nothing proves nothing unless the sanitizers are live in it.
2. `pc_selftest`, `pc_gputest`, `pc_gpusoft`, `pc_gtetest`, `pc_cdtest`, `pc_xatest`, `pc_xaplay --dummy`, `pc_padtest`, `pc_padinput`, `pc_datatest`, `pc_threadtest`, `pc_libgtetest`: exit 0, their own PASS line, no sanitizer text on stderr.
   **`pc_functest` runs in parallel** (`run_functest`; m7-sanpar): one process per function through `functest_par.py` (the scheduler of `make pc-test`: `--list`,
   `--only F`, longest first, process groups, timeouts, `PC_JOBS` cap, nice 19; one program in the count, the summary line is unchanged). What differs from the
   normal run: (a) the children inherit the environment, so `ASAN_OPTIONS`/`UBSAN_OPTIONS` are exactly the ones `san_test.py` sets; (b) **no `RLIMIT_AS`**:
   ASan reserves ~14 TiB of address space for its shadow (`ulimit -v` of 4, 16 or 32 GiB each end in `ReserveShadowMemoryRange failed`), so the normal run's 4 GiB
   cap cannot apply; measured instead, a sanitized child peaks at 40-65 MB resident (`Nearobj_append_pair` 65 MB, `Card_slot_save_load` 57 MB, `Contact_test_object` 54 MB,
   `st05_Stg_step_title_continue` 50 MB, `func_80054E54` (now `Moji_cmd_97_choice_select`) 40 MB: the five longest-running or largest), so 12 at once is under 1 GB and the CPU, not memory, is the limit
   (`--functest-jobs N` lowers it); (c) a child **fails on any sanitizer report in its output** (`functest_par.py --fail-on`, the pattern `SANITIZER_REPORT`; stderr is
   merged into the child's output) on top of functest_par's rules (exit 0, exactly one PASS line for one function with checks, no FAIL line); (d) the sanitized
   timings live in `build/pc-san/functest-times.json`, never in the normal build's file. A UBSan report halts one child, not the run, so the FAIL line is
   `pc-san: pc_functest [f1, f2] FAIL: ...` followed by every failing function's whole output. Measured 2026-10-17 on `c0eb7972`+4 header commits: 234 functions, 12
   at once, 354 s wall (the longest function, `Chase_step_toward_player_with_yaw`, 242 s; the children sum to 3,793 s); three functions fail (findings, not fixed by m7-sanpar):
   `support_func_801DA7DC` (`support/support_screen.c:1434`, a misaligned `SupDB` access: mml-coder3), `st05_func_8010FE4C` (`src/pc/functest/st05_func_8010FE4C.c:126`, removed by eaa2f76679, index 64
   out of bounds for `u32 [64]`) and `st05_Stg_turn_shoot_substate` (`st05/companion_attackers.c:662`, index -2 out of bounds for `SVECTOR [11]`).
3. `pc_gtetest --replay` on `make pc-gte`'s stream (seed 1, 60,000 vectors, 11.7 million operations; `--gte-count N` for fewer; written under `build/pc-san/gte/`), whose
   output must equal the normal build's replay byte for byte (when `build/pc/pc_gtetest` exists).
4. `pc-cd`, `pc-xa`, `pc-data` and `pc-gtelib` through their wrappers (`--program build/pc-san/<program> --out build/pc-san/<dir> --no-build`) on the sanitized
   programs and the disc image(s); skipped, loudly and in the last line, without `disks/us/MML.cue` and `extract/us/disc.xml` (`--no-disc` skips on purpose).
   The check programs' stderr goes to the wrappers' logs (`cdcheck.log`, `xacheck.log`, `datacheck.log`, `gtelib.log`), not to their own output, so `san_test.py` scans those
   logs for sanitizer reports (a CD negative run can end with a leak report and still exit with the code the wrapper expects: the verdict would be a PASS).
   `cd_check.py` takes the `syms.ld` and `build.ninja` beside the selected `--program`, so the sanitizer tree needs no `build/pc` output.
5. **The game** (`pc_game`, the sanitized build of `make pc-game`) on the scripted path, through `game_run.py --program build/pc-san/pc_game --log
   build/pc-san/game/pc_game.log --press cd:9+400 START --press cd:9+700 CROSS --frames 9000` (scratch card, own process group, the run's `--timeout` is
   the step's): `game_run.py` must exit 0 (a `pc_missing_*` stop line, as the normal build ends today, or a return with the frame bound), both presses must go
   down, and neither its output nor the log may hold sanitizer text (a leak report at exit is only text, so the log is scanned as for the wrappers). Needs the
   disc image like step 4 and is skipped with it. ~6 s, deterministic (the virtual clock; no wall-clock input), so it stays in `make pc-san-test`. The user path
   (`--press cd:9+400 START --press cd:9+700 START --press pass:4400 START --frames 12000`) was run by hand and reaches the same stop; it is not repeated in the
   test (same code up to the stage load, 3 s more). **Then the same run on the CHD** (m7-chdsan1: `--chd disks/us/MEGAMAN_LEGENDS.chd`, log
   `build/pc-san/game-chd/pc_game.log`, same pass rules), so libchdr's decoder runs under the sanitizers; it needs only the CHD, the last line says
   `CHD game run ran` or `SKIPPED (no ...)`.

**Run discipline.** Before anything runs, every output directory (`gte`, `cdtest-work`, `xatest-work`, `padtest-work`, and `cd`, `xa`, `data` for the wrappers) under
the build directory is checked and emptied: a symbolic link among its components or inside it, a file with another hard link, or a path outside `build/` is a
setup error (exit 2, nothing written; the same rule as the other wrappers). Each program runs in a process group of its own, stopped as a whole (SIGINT, SIGKILL
5 s later) on a timeout and when SIGINT/SIGTERM/SIGHUP reaches the runner (exit 128+signal), so a wrapper's child never outlives it; `ci_local.sh` kills its step's
group, which reaches the runner, and the runner forwards it. `ci_local.sh` follows its TERM with a KILL of that group 2 s later, and the programs' sessions are not in it,
so after a signal the group's SIGKILL deadline is 0.75 s (`SIGNAL_GRACE`, `stop_group`), also when the signal arrives during a timeout's longer grace and when a child
ignores SIGINT: the detached group is gone before ci_local's KILL can end the runner. `tests/test_san_test.py` replays that sequence (TERM, 2 s, KILL, production timing,
an INT-ignoring child). A SIGKILL of the runner itself cannot be forwarded.
The game step nests a second group: the runner starts `game_run.py` (group 1), which starts the game in a session of its own (group 2). The runner's SIGINT reaches
`game_run.py`'s guard only, so `game_run.py` stops group 2 itself, before it exits, with its own signal-aware deadline (`game_run.stop_group`, `SIGNAL_GRACE` 0.3 s
from the signal, also when it arrives during the cleanup of `game_run.py`'s own timeout, whose normal grace is 2 s): about 0.4 s in all, inside the runner's 0.75 s, so
the runner normally never has to kill a supervisor whose child it cannot reach. On a loaded host `game_run.py` (at nice 10, under the runner's `nice -n 10`) may
not finish by the runner's deadline; the runner's forced SIGKILL then also takes every descendant of its group, whatever its session (`san_test.descendants`, one
/proc snapshot read before the kill; m7-harden6 r1: a game left running forever under contention, the cause of a merge-time flake of the test below). Chosen over a shorter caller-supplied grace (a signal during the 2 s cleanup would still
wait it out) and over the runner supervising the game's group directly (it would have to know the game's pid and `game_run.py`'s argument rules).
`tests/test_san_test.py` runs the real `run()` around the real `game_run.run()` around a game and a child that ignore SIGTERM, SIGINT and SIGHUP, the signal at the
start, in the middle and 1.5 s after start with a 1 s timeout (aimed at the 1.0-3.0 s cleanup window, which the test does not observe being entered,
so under load that case may land before the cleanup begins; m7-d16sweep4 r1, harden6 review P3): the runner ends by itself (143) and the game's processes then die with no help from the test (each wait on its condition, at most 60 s; m7-harden6 r1, before it a fixed 1.5 s and one instant look, which a loaded host broke); it fails with the old `game_run.py`. `test_the_forced_kill_reaches_a_descendant_in_a_session_of_its_own` covers the descendant kill.

**Result (M6 task 12): no finding in any program.** The one thing the sanitizer tree changed was the compiler's `-Wclobbered` analysis of
`src/pc/cdcheck/cdcheck.c` (setjmp/longjmp): the setjmp part now lives in a helper with `volatile` locals. `-Wextra` already contains `-Wclobbered`
and the runtime and the programs build with `-Wall -Wextra -Werror`, so the normal build needs nothing added; the sanitizer tree is the stricter detector.

**Result (M7 `m7-sangame`): the game under the sanitizers, two findings in two files, one defect class.** `build/pc-san/pc_game` stopped at once on UBSan's
`object-size` check at `game_states.c:121`; after that one was fixed a scratch tree with `-fsanitize-recover=undefined` (one run lists every site on
the path) showed the rest: 23 sites, all in one function, `Fade_task`. Nothing from ASan, nothing else on either path.
- `src/main/game_states.c:121` `func_800155A4`: `*(s32 *)state = 0;` with `state = &D_800C1B10` declared `s8` ("store to address ... with insufficient space for an
  object of type 's8'"). Cause: the file declared Game_work's first byte only while a `GameRec` of 0x210 bytes is
  its own type (a declaration too small; class (c)). Fix: `extern GameRec D_800C1B10;`, `state->state`; `func_800155A4` and `Game_check_soft_reset` (which reads the byte as `D_800C1B10.state`) still MATCH.
- `src/main/cd_loader.c:409-437` `Fade_task` (the fade task, FUNCTIONAL, 23 sites): `(FadeCtl *)&Fade_ctl` with `Fade_ctl` declared `s8`, and the same
  bytes also reached as `Fade_ctl_phase` (+1), `Fade_timer` (hA) and `D_80098A76` (hE). Same class. Fix: `FadeCtl` moved up and declared as the symbol's type
  (`extern FadeCtl Fade_ctl;`, its first byte `kind`), the fade task uses `c->mode`/`c->hA`/`c->hE` for those (one object instead of overlapping
  declarations); `func_80017E94` (matching) reads `Fade_ctl.kind` and still MATCHes.
After both, the sanitized game ends where the normal one does on both paths (`st00:Stg_tile_trigger_wait` today), with no report. Findings of this kind will
recur whenever a new function casts a small declaration to a record; `make pc-san-test` now catches it.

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

Moved to `docs/pc-ordering.md` (heading `## Game ordering tables and primitive buffers`; the measured OT and primitive-buffer sizes, the `.psxprim` proposal).

## Software GPU

`src/pc/gpu/gpu_soft.{c,h}` (in `libpcrt.a`, not game-facing): a 1024×512 16-bit VRAM (native memory, not in `ps1ram`), the
GP0 command decoder, the GP1 state and a software rasterizer. **Rounds 1 and 2 of task 5** (this section and the next two);
round 3a ("Comparing with PCSX-Redux", now `docs/pc-redux.md`) compares VRAM with PCSX-Redux on synthetic scenes, and task pcfid applies the user's
"hybrid" ruling of 2026-10-02 to the result (`docs/pc-redux.md`, "What was applied"). Written from psx-spx (the GPU pages: rendering attributes,
polygon/line/rectangle commands, memory transfer commands, other commands, display control, status register, versions,
texture caching, and the CDROM file formats page for the TIM layout); psx-spx gives no rasterizer arithmetic, so where it is
silent `gpu_soft` copies the behaviour PCSX-Redux was measured to have (the R items of `docs/pc-redux.md`, "What Redux does", marked **R4, R6, R9, R10, R14, R15** in the code and the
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
   Task r9rule1 replaced that fit with Redux's exact rule (x gradient from the row through the middle vertex, rows started on
   the left edge; `docs/pc-redux.md`, R9).
3. Lines (**superseded by R6**, task pcfid): was a DDA along the major axis with round-half-up minor coordinate and colours.
   Now R6's geometry (drawn from the left vertex, the x-major/y-major formulas) and Gouraud colours; both end pixels are still
   drawn (psx-spx), a line of two equal vertices is one pixel in the first colour, lines are still dithered (psx-spx; Redux does not, R7).
4. The draw area's right/bottom coordinates are inclusive.
5. A quad is the triangles 0,1,2 and 1,2,3; vertices 0 and 3 are never compared. **Superseded in part by task gpuquad1:**
   an oversize edge in either triangle leaves the whole quad undrawn (psx-spx: the polygon is not rendered; Redux agrees,
   scene `quad-oversize`); only the 0-3 pair stays a CHOICE (`docs/pc-redux.md`, "Oversize quads").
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

Moved to [`docs/pc-redux.md`](pc-redux.md) (the whole section, unchanged, with its subsections: `make pc-vram`, the
measured record, the results before and after the ruling, "What was applied").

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
  `gte_mfc2/cfc2(n)` (a statement expression), `gte_lwc2/swc2(n, ptr, off)` (`"memory"` clobber; `gte_lwc2_m(n, ptr, off)` is the LWC2 without it, the loaded word an `"m"`
  input, so a store to that word stays before it and other memory values may stay in registers across it), `gte_cmd(imm25)` (`cop2`),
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
rebuilds the replay program itself before it judges (`nice -n 19 ninja -j16 build/pc/pc_gtetest` through `build/pc/build.ninja`, which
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

The [PBP reader](pbp.md) supplies raw sectors through the same interface as CHD and BIN/CUE. Both `--chd` and `--cue` detect PBP by its header. The drive timing and US executable check apply to all three.

Moved to [`docs/pc-cd.md`](pc-cd.md) (the whole section, unchanged, with its subsections: the disc image reader, the
drive model, the libcd calls, XA, the measured record).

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
| `src/pc/features/input/input.{h,c}`, `input_sdl.h` | the 2.0 input layer ("The 2.0 actions" below): look, OK, mouse bindings; in `libpcsdl.a` |
| `src/pc/features/aim/aim.{h,c}` | 2.0 mouse and right-stick aim ("2.0 aim" below): the handlers of the game's aim hooks; in `libpcsdl.a` |
| `src/pc/features/input/bind.h` | what can be bound and by which input, and the capture of the next press ("Changing the bindings" below); in `input.c` and `pad_sdl.c` |
| `src/pc/features/options/bindings.{c,h}` | the bindings page's model: rules, messages, settings file; in `libpcrt.a` |
| `src/pc/padtest/padtest.c` | `pc_padtest`, `make pc-test` (no SDL3) |
| `src/pc/padinput/{padinput,base_pad,actions,aim}.c` | `pc_padinput`, M6 exit test 5, `make pc-test` (SDL3, dummy video driver, virtual gamepad) |
| `src/pc/runtime/sound_clock.{h,c}` | the sound side of the clock (D9 S6, "Sound clock (D9 S6)" below): the 49/10 frame accumulator, the sink, the sequencer tick per vblank; in `libpcrt.a` |
| `src/pc/cd/xa.{h,c}` (resampler) | `pc_xa_resample`, `pc_xa_to_sound`: XA at 37,800 / 18,900 Hz into the sound sink at 44,100 Hz (D9 S6) |
| `src/pc/selftest/sound_clock_test.c`, `xa_resample_test.c` | their tests, in `pc_selftest` |

### What the game uses (the inventory; the scope of the HLE)

Static counts at call sites of the matching build's code (game code, not the library's own text):

* **`VSync`:** 26 sites in main, 3 in LOGO, none in an overlay. Main: `VSync(1)` 23 sites (22 use the return value, 1 does not), `VSync(0)` 2, `VSync(0x48)` 1 (the long wait of the card code). LOGO: `VSync(0)` 3 (return unused).
  `VSync(1)` is a **free-running timer**: `t = VSync(1); work(); elapsed = (VSync(1) - t) & 0xFFFF`, so the call must advance time and return a growing value. No other argument is passed, so a negative mode is a loud failure
  (the library's own card text calls `VSync(-1)` 19 times, in main and in LOGO, as a vblank count for time-outs; it is library text, not game code, and is not run).
* **`VSyncCallback`:** 2 sites in main (one installs `Frame_vsync_cb` again after a memory-card pass, one at start-up), 1 in LOGO. The function installed is one line: it adds 1 to a counter (`Frame_vsync_count`
  in main) that the main loop spins on. **The spin is a plain load loop, not a call: it can only end if the loop reaches the clock through an idle hook (`PC_HOOK(idle)`, task 12);** nothing in this layer can make it end.
* **`ResetCallback`:** 2 sites in main (start-up, and after the card pass), 1 in LOGO. **`StopCallback`:** 1 (before the card pass). **`SetVideoMode`:** 1 in main and 1 in LOGO, both `SetVideoMode(0)`.
* **`InitPAD`:** 1 in main, 1 in LOGO, both `InitPAD(buf1, 8, buf2, 8)` (two 8-byte buffers, in main's and LOGO's data). `StartPAD` 1 + 1, `StopPAD` 1 (LOGO), `SendPAD` 1 (LOGO), **`ChangeClearPAD(0)`** 1 + 1.
* **Pad bytes:** the game's reader (`Pad_update`) takes byte 0, byte 1 >> 4 (the id), the halfword at +2 complemented, and **the word at +4** (copied to a work field): bytes 4 to 7 of the buffer are read, so the HLE fills them (zeros [A]).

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

### The 2.0 actions

`src/pc/features/input/` adds three actions that are not PS1 buttons: look X, look Y and OK (`docs/design-2.0/controls.md`). `input.h` is what a feature includes (no SDL type);
`input_sdl.h` is for `src/pc/sdl/`. `pad_sdl.c` hands every event on to it and ORs in the PS1 buttons the player bound to the mouse (none by default). `video.c` attaches the window.
- **Use:** `pc_input_want(user, actions)` turns an action on, `pc_input_set_screen` says play, text or menu, and `pc_input_pass` once a pass latches the values the getters return. Only 2.0 aim wants a look, and only while it is on
  ("2.0 aim" below); otherwise the mouse is never captured. `input_screen` (`pc_main.c`) answers the screen in both control schemes: the title counts as a menu from PRESS START on (its intro and demo do not).
- **Look** is in the game's angle units (4096 a turn), whole units with the fraction carried: one unit a mouse count, up to 72 (0x48) a pass from the right stick [A]; right and up are positive.
  The stick has a round dead zone of 8000 of 32767 and a squared curve [A]. Motion is summed between passes and used once.
- **Relative mouse mode** is on only while look is wanted, the window has the focus and the screen is not a menu.
- **OK** follows Cross's key, gamepad button and mouse button until `ok` is bound. The mouse button bound to OK (left by default) counts only if it goes down while a text box or a menu is up.
  There it is Cross in the pad mask too, in both schemes; in 1.0 a mouse button the player gave to a pad button stays that button. One held as play begins or ends does nothing until it is pressed again.
  Presses come from the events of keys, gamepad buttons and mouse buttons, so one shorter than a vblank counts; a trigger bound to OK has no such event and is looked at once a vblank.
- **Arrow keys in 2.0** (`pc_pad_sdl_menu_arrows`): scheme 2.0 moves with W, A, S and D and binds no arrow key. While a menu or a text box is up an arrow key without a binding is a direction too; one with a binding is that button only, everywhere. One held as play begins or ends counts from its next press.
- **Without the focus** look and OK are neutral on every pass, and nothing pressed or moved then arrives when the focus is back (a button still held is held, not pressed). The pad bytes do not follow this rule:
  they are 1.0's, a background gamepad included.
- **Wheel:** a notch holds its button for three vblanks and lets go for three; at most four notches wait [A]. For OK the wheel is counted apart from the pad bytes: only what is turned with the focus,
  from zero after each focus change, so a part of a notch turned in the background is never part of an OK.
- **`pc_input_look_mouse()`** says whether the mouse (1) or the right stick (0) looked last; the crosshair asks it. **`pc_input_look_stick()`** says whether the right stick, out of its
  dead zone, had a part in the look of this pass, and **`pc_input_stick_there()`** whether a gamepad is open: the stick's crosshair asks both (m7-padcross20a).

`pc_padinput` tests it: `base_pad.c` drives random keys, gamepad and mouse input and compares port 1's bytes with a frozen copy of 1.0.1's input code; `actions.c` scripts the actions.

### Changing the bindings

`bindings.c` holds the table the player sees and puts it into the input layer through `bind.h`, at the start (`pc_bindings_start`, after the options) and
at every change. Its rules are in `bindings.h`; the page that will draw it is in [options-menu.md](design-2.0/options-menu.md), "The bindings sub-page, for whoever draws it".
- **The gate** (`pc_input_gate_event`, `pc_input_gate_pad`) sits in front of `pad_sdl.c`'s keys, mouse and polled gamepads. While a press is captured nothing passes. At its
  end, and at every change, all that is held counts as let go until it really is (`pc_bind_let_go`), the rest of a flick of the wheel included. The pump asks `pc_input_owns_key` first, so a captured Escape or F11 does not act.
- **A settings file that asks for the impossible:** a bad name, and an input a second row has too, take the default with one `using default` line. A default
  that another row's saved input took is swapped with that row's default, without a line. Cross, Triangle, Up, Down and Start without a key or mouse button of their own get their default key back.
- **Tests:** `tests/test_pc_bindings.py` drives the real pump with SDL events: after random changes, pressing an input holds what the rows showing it say and nothing else.

### 2.0 aim

`src/pc/features/aim/` is control scheme 2.0's aim (`docs/design-2.0/controls.md`, option B, hooks 1 to 3): the mouse or the right stick turns Mega Man and aims up and down, and shots go where he
aims, standing or walking. **On by default for a player, off in a developer run.** The option table calls `change_scheme` at startup and on Options close. It resets the input and aim state and installs or removes the aim hooks
between passes. `--aim-2.0` and `--run-shoot` are developer aliases for `--option controls.scheme=2.0` and `--option game.run_and_shoot=on`. Run and shoot is independent.
- **The 2.0 pitch** is a value `aim.c` keeps (-0x200 .. 0x200, the game's manual limits; a positive pitch shoots **down**: `Projectile_init_homing` turns (0, 0, -1) by it and y grows downwards). The game's own pitch field (+0x108 of the player record) is zeroed by the game in several
  places and is only its copy in the aim stance. It starts at 0 when the option is switched and when the player is placed at a spawn point.
- **Once a pass:** `pc_game` calls `pc_aim_pass`, then `pc_input_pass`, at the top of each pass (`pc_hooks_set_pass_start`). The look taken there reaches Mega Man only through `PC_HOOK(player_input)`, and
  a look that hook did not use is dropped at the next top: a scene, a menu or a text box, where the game does not read the pad for him, never sees mouse or stick, also not afterwards.
  The fraction of a unit the input layer keeps from pass to pass is dropped with it (`pc_input_look_restart`, which is why `pc_aim_pass` comes first): after a scene the first pass that reads the pad
  turns by its own look alone. Between two passes that both read the pad the fraction stays, so slow motion adds up.
- **Order at the top of a pass** (`pc_hook_frame`, `src/pc/runtime/hooks.c`): a hook that sets what the features are (an option table that switches one on or off) runs before the pass start above; the
  pass start runs before the input observer (the scripted pad) and the pass observer (the dumps), which see the pass as the features set it up; the frame bound is last.
- **The hooks** (`include/pc_hooks.h`; dispatch in `src/pc/runtime/hooks.c`, handlers installed with `pc_hooks_set_aim`):

| Hook | Site | What the handler does |
|---|---|---|
| `player_input` | `Player_step_input`, after the pad row is copied into player 0's record (not on the scripted or cleared branch) | heading +0x56 += look X (mod 0x1000), 2.0 pitch += look Y (clamped); the turn buttons (+0x128, +0x12A) are cleared from the four input words |
| `aim_pitch` | `Actor_action_aim_target`, before each `Camera_set_aim_pitch` call | manual path: +0x108 = the 2.0 pitch, +0x10C = 0 (over what the stance's entry and pitch buttons wrote); lock-on path: +0x108 is this pass's shot pitch; the 2.0 pitch is left alone |
| `shot_pitch` | entry of `Camera_get_shot_pitch` | the shot takes the 2.0 pitch, the aim camera up or not; while the lock-on follows a target, the pitch the lock set |
| `manual_aim` | `Actor_manual_aim_requested`, after its test of the saved option Game_work +0x56 | manual unless the lock-on button, the game's +0x13E action (L2), is held, or a gamepad holds the stance's own, +0x140 (R2); the first step of a lock sets +0x108 and its speed +0x10E to 0 |
| `player_placed` | entry of `Player_place_at_spawn` | the 2.0 pitch = 0 |

- **Lock-on** is the game's own and runs only while the lock-on button is held, in the aim stance, with a target; on a gamepad the stance's button, R2, locks on alone, as in the original (`Nearobj_pick_nearest`: the nearest object the game allows within 2000 units,
  also behind him). It turns his heading and moves +0x108 to the target's elevation, at most +-0x1C0; shots and crosshair take that pitch from the step that followed the target up to the next
  pass that reads the pad. The player's own 2.0 pitch is moved by the look alone, also during the lock, and is the shots' again as soon as the button is let go, the target is gone or he leaves the
  stance; the heading stays where the lock turned him. Until m7-lockaim20a the lock wrote into the 2.0 pitch: one lock on something near and low left every later shot, standing or running, going
  into the ground until the mouse was moved up. The steps during the hold are the original's,
  a steep angle at something close included; a pass without a look leaves his heading as the game wrote it, so nothing the game works out from it is a unit off. A target lost with the stance still held takes the camera from the lock's pitch to the player's own in one pass. `tools/pc/lock_aim.py` plays it in the real game against a model of its own (`docs/commands/pc.md`). Whether the locked shots hit is `tools/pc/lock_shots.py`'s question.
  A lock starts from level, as the original's does, not from the player's own pitch. The press of a gamepad's R2, or of L2 before it, levels the player's own pitch, and a lock held on a gamepad keeps it level: no crosshair shows
  what the stick left it at once he has not aimed for a second (the stick's crosshair, below). So with no target, or once the target is dead, the shots of the hold go straight ahead, and the stick may move the aim from there. With keys and mouse the player's own pitch is kept.
- **Up** is negative in the game's pitch (`Projectile_init_homing`: a shot's y velocity follows +sin, and y points down), positive in the look (`pc_input_look_y`): the hook subtracts. Until m7-lockup20a it added, so
  the mouse or stick pulled down sent the shots into the ceiling, and a gamepad's R2 alone took the stance without the lock.
- **The game's own turns** (quick turn, thrown on his back, door, stage change, scene) are the original's: the 2.0 hook only adds the look, so the heading they end at stays, for body, view and crosshair.
  What can look like a quick turn that springs back is the lock-on: 2.0 has it on L2 with R2, where the original has the stance without the lock, and it turns him to the nearest target
  (`tools/pc/turn_aim.py`, case `seen`). Forward then leads where he looks (cases `walk_pad`, `walk_keys`, `walk_stick`, `walk_mouse`).
- **Crosshair:** `pc_aim_crosshair()` gives the rotation a shot fired now is launched with (his heading, and the pitch `shot_pitch` answers) and whether it is to be shown: the option is on,
  the game read the pad for him in the last pass, and either the mouse looked last (always, as before) or, with a gamepad open, **he aims with it**
  (m7-padcross20a, the user 2026-12-25; the one definition is `aim.h`'s): in the last pass or one of the 30 before it (one second, so it does not blink
  between two moves) the game read the pad for him and the right stick was out of its dead zone, or he stood in the aim stance (action 0x0E), or a
  weapon's action ran (+0x174 & 0xC0). Every pass of the game loop counts for the 30. While he only walks, jumps or turns with the buttons there is
  none; a change of the scheme forgets that he aimed; without a gamepad nothing has changed. `tools/pc/crosshair_join.py` judges the rule on every
  picture of its `stick*` and `no_pad` cases from the game's own memory, and `tools/pc/crosshair.py --stick` aims the real shots with the stick. The heading is read from his record when the crosshair is asked for, not kept from hook 1: the mode step that follows the hook in the same pass
  turns him too (the lock-on turn of the aim stance, the quick turn), and a shot takes the heading of the moment it is spawned (`Player_start_hit_effect` copies +0x56 into the shot's +0x64,
  `Projectile_init_homing` launches it with that yaw and `Camera_get_shot_pitch()`). The PC presenter draws the mark when the mouse is captured.
  The overlay keeps a projection per draw page and selects the displayed page at presentation. A mark goes to the window one pass after its capture (`pc_frontend_sight_pass`):
  while the frame loop waits at the top of a pass, the page that pass will draw on still shows the picture of two passes ago. The white cross and black outline scale with picture height.
  Options and the Skip prompt hide the sight, and so do the player's long actions in which no shot can start (`no_shot_for_long`, `src/pc/game/frontend.c`; table below).
  Changing the control scheme clears both pages. A fresh mouse look is needed after switching back to 2.0.
  The sight steps from the muzzle to first map contact or expiry. It calls
  `Map_probe_move_blocked` with the projectile bounds. For slot 5 it first calls
  `Contact_move_effect` at each point and stops on the first bounce. The sight
  restores the scratchpad before returning.
  The damage handler never runs for the sight. Steering after launch and bounces
  are outside this prediction.

  It also stops at what the shot would hit: [the sight's targets](pc-crosshair-targets.md).
  At a corner the sight takes the current surface each pass. A change in depth
  can shift its projection because the muzzle is offset from the camera.
  For an ordinary blocked stride after launch the sight tries its 128 parts in
  order from the last free position and takes the first blocked one. (Seven
  halvings did this before; past a corner the way can be free again, and in a
  jump they found the wall behind it, 8 pixels off for one pass.) A wrap or a
  blocked muzzle has no such parts. There is no time smoothing.
  A bounce of weapon 5 stays on the shot's whole step, where the game itself
  bounces it. So its mark can step 3 to 6 pixels along a side wall, also
  backwards, while he turns: on a side wall at x = 2569 the bounce moved in
  steps of about 45 units in depth. Halving that step was tried and refused:
  against real shots the error grew from 1.131 to 6.621 pixels (limit 4).

  Stage 0, buster without firing, passes 1351–1496 inclusive. Each cell gives
  the largest one-pass move on one surface in PS1 pixels and the number of
  passes with a rightward or upward component (the original turn test).
  Zero counts of mouse motion means 146 passes standing still.

  | Tilt | −4 counts | −1 count | Still | +1 count | +4 counts |
  |---|---|---|---|---|---|
  | −40 | 1.414 / 26 | 1.414 / 28 | 1.414 / 12 | 1.414 / 26 | 1.414 / 21 |
  | +120 | 1.414 / 15 | 1 / 8 | 1 / 2 | 1.414 / 11 | 2.236 / 12 |

  The surface changes moved the mark at most one pixel (+120, +1 at 1415).
  At −40, +1 the mark stays at (151,135) across 1442–1443. It moves one
  right at 1444. Small reversals remain as the animated muzzle changes the
  contact and the projection rounds to pixels, even at rest. No rightward
  or upward component exceeded one pixel. The largest move at +120, +4
  was one left and two down at 1415, both hits on x = 2576. See the
  `TURN` lines from `tools/pc/crosshair.py` for each hit and screen delta.
  Actions without a free shot (4, 7, 12) use the buster sight.

  Launch and flight rules from `src/main/weapon_attacks.c` and the numbered
  `src/ovl/shl_*` handlers follow. R is `Weapon_get_slot_range` for that slot.
  Speed is in world units per update, gravity is positive down and one turn
  is 4096. The sight stops after 256 advances for 10 and 11 and hides the
  mark if the map probe still has no hit.

  | Slot | Speed and acceleration | Pitch relative to aim | Flight limit | Spread and steering |
  |---|---|---|---|---|
  | 1 | Homing speed table at player +4FE | 0 | R updates | Straight until homing flag +03 and target |
  | 2 | 100, or 120 at signed +507 ≥ 3 | Random | R updates | Pitch and yaw each twice a draw from −2…1, −4…3 or −8…7, mean −1 each |
  | 3 | From rest +8 for 15 updates, then 120 | 0 | R updates | Straight |
  | 4 | Follows owner, extends by four times the displacement | Owner | Owner timer +51A | None |
  | 5 | R from launch table, gravity 2, components limited to ±96 | 0 | 151 advances or landing | Can bounce |
  | 6 | R + 0…31, gravity 2 | −16…−31 | 90 advances | Centre yaw unchanged, pairs at ±128 and optionally ±256 and ±384 plus 0…31 each. Sight uses centre yaw, pitch −24 and speed R + 16 |
  | 7 | Attraction speed table within radius R | Owner | Owner timer +532 | Pulls objects |
  | 8 | Speed table at level +536 | Random | R updates | Pitch and yaw each twice a draw from −4…3, mean −1 each. The sight uses zero spread. Homes with target |
  | 9 | 50 | 0 | R / 50 − 1 advances | Attaches |
  | 10 | R, gravity 2 | −128 | Until contact | None |
  | 11 | 40, gravity 2 | Forced horizontal | Bounces, grounded timers 240 and 60 | None |
  | 12 | Owner aim vector scaled by 160 | Owner | Owner timer +55A | None |
  | 13 | Starts 30 ahead, extends by eight times the level factor per update | 0 | Up to 64 segments | Straight |

- **Crosshair by action** (the action byte +9; a shot starts only where the action's first step asks `Actor_try_weapon_request`, `src/main/actor_actions.c`). Short actions keep the sight: one
  that blinks at every jump or roll is worse than one that is early by a moment. The mode byte `kind` other than 1 (out of life, posed by a scene) hides it too.
  So does an area without weapons (a town: `Stage_enter_selected_area` clears both slots, +0x170 and +0x171), where the button kicks.

  | Action | What he does | Can a shot start? | Sight |
  |---|---|---|---|
  | 0, 1, 2 | stands, walks, runs or turns in place | yes | shown |
  | 3 | skates, as long as the button is held | no | hidden |
  | 4, 6 | held turn, side step | yes | shown |
  | 5 | quick turn | no, short | shown |
  | 7 | jumps | yes | shown |
  | 8 | falls, lands | yes | shown |
  | 8 with animation 0x25 or 0x29 | gets up after action 0xC | no | hidden |
  | 9 | leaps sideways | no, short | shown |
  | 0xA | is pushed off a wall part | no, short | shown |
  | 0xB, 0xC | is hit, is thrown on his back | no | hidden |
  | 0xD | hangs from a ledge until a button | no | hidden |
  | 0xE | aim stance, lock-on | yes | shown |
  | 0xF | holds the saved pose, then 0xC (no code that starts it was found) | no | hidden |
  | 0x10 to 0x14 | is held or posed for a scene | no | hidden |
- **Sensitivity and invert** are the input layer's (`[mouse]` and stick keys of the config file).
- **Open: up and down.** `pc_input_pass` gives a mouse moved up (or a stick pushed up) a positive look, and `aim.c` adds it to the pitch, so without the invert setting a mouse moved up aims down
  (seen in the game: `*look:0,120`, SDL's down, gives pitch -120 and a crosshair in the upper half; m7-crosshairjoin20afix1).
- **Not measured at run time** (no play test was made): the look of a turn that skips the
  turning animation, and turns during modes the game itself never turns in (a ladder, a hit reaction): the hook turns him on every pass that reads the pad.

Tests: `pc_padinput` (`src/pc/padinput/aim.c`: scripted motion and stick values on a record of its own: exact angles per pass, the sum over 300 passes, both pitch limits, the shot's pitch against the
crosshair, scenes, menus, text boxes and focus loss, and the fraction of a unit across a scene and a text box) and the function tests `Pc_aim_hooks` (the hook sites in the game's C, with
recording handlers) and `Pc_aim_lockon` (the handlers of `aim.c` itself under the game's aim-stance step, through a lock-on turn, then a shot spawned and launched by the game's code: its
launch rotation is the crosshair's; and random play with and without the lock-on button, which must leave the same pitch).

### Assumptions [A] (all in one place each: `clock.h`, `libetc.c`, `pad.h`, `pad_sdl.h`)

A1 the 150-tick frame and 263 lines (psx-spx's 59.94 Hz taken as 60). A2 delivery order at a boundary: CD events due first, then counter, pad, callback. A3 one deferred callback for vblanks that fall due inside a callback; nesting limit 16.
A4 `VSync(1)` takes 1 tick and returns floor(now·263/150) (under `--cd-timing cpu`, the default since 2026-11-11, it charges Redux's measured 65 cycles instead: m7-inphase6, "VSync(1) and the loop head's library calls"). A5 `VSync(0)`/`VSync(n)` return the lines since the previous wait; `VSync(n)` counts n vblanks from the last wait (or `ResetCallback`). A6 `ResetCallback` removes the callback function, keeps the counter.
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
`pc_game --press MOMENT BUTTON[+BUTTON...][,HOLD]` (repeatable, up to 200,000 presses in all, `pc_pad_script_add`; the bound was 32 until `m7-jevpc`; `src/pc/runtime/pad_script.{c,h}`) names the moment like `--dump-at` does (`pass:P` or `cd:N+K`, "Same-moment frames"),
the buttons by name (`SELECT START UP RIGHT DOWN LEFT L1 L2 R1 R2 TRIANGLE CIRCLE CROSS SQUARE`, joined by `+` for a chord) and a hold in **passes of the frame loop** (default 6, 1..1,000,000).
At the loop top that is the moment the mask goes into the pad core (`pc_pad_set_mask`, the path the SDL keyboard feeds; the core hands it to the game at the next vblank, in the wait of that pass);
HOLD tops later it is cleared. Presses may overlap (ORed) and each fires once; one whose moment was passed over never fires. The observer is a second slot in `hooks.c`
(`pc_hooks_set_input_observer`, called before the dump observer at the same top), so presses and dumps share a run. Every change of the mask prints
`pc_game: pad mask 0x.... (press|release) at pass=.. cd=.. since=.. vblank=.. stage=.. window=..`; `--trace-state` prints `pc_game: state at ...` whenever `Game_stage` or the stage window's word
changes (the run to a menu). Each press also prints its own events, `pc_game: press K MOMENT BUTTONS down|up at pass=.. cd=.. since=.. vblank=.. stage=.. window=..` (K = the press's
number in the order of the program's arguments, so a press given after `--` to `game_run.py` is numbered before its own `--press` pairs; `pc_pad_script_events`): the observations the Redux comparison checks, below. MOMENT and BUTTONS are **rendered from the parsed press**, not kept from the text given: the buttons in the order of the list above, each once (`redux_frame.load_presses` normalises the moments file's `button` the same way, so both sides print one text), so no chord is refused for its length (all 14 buttons are 72 characters). `--press` is refused with `--window` (the SDL input owns the mask there).
**`PC_FBCENSUS_DIR=DIR`** (environment; a developer hook, m7-fbcensus20a) starts the framebuffer census (`src/pc/gpu/fbcensus.h`): an observer at the software GPU's input that changes nothing the game or the picture sees (a headless run, which has no software GPU, gets it installed for the census) and writes `DIR/<name of the last --press-file, without .press>.fbcensus.tsv` when the program exits (`run` without a press file; written under a temporary name and renamed, so a table with the final name is whole). Unset or empty: nothing is installed. Measured on three replays (MJS 261222-072705-68727f at `6ce2d01d19`; `long-play`, `support-card`, `support-save2`): each ends with the same verdict and the same message with and without the census (`long-play` and `support-card` pass; `support-save2` failed the same card check in both, because the check then read the 1.0 card instead of the `-2.0` one; repaired by m7-releasecard20a), and takes about 4.7 times as long with it (`long-play` 468 s against 2,211 s: a headless run draws every primitive then), so a replay under a time limit needs a longer one. A folder that cannot take the table's name is a set-up error. The table's name is the press file's bare name (a name with path syntax left in it is refused), and the table is created only inside `DIR`. The Windows build has no writer: with the variable set it prints one line, takes no census and installs no software GPU. The tables (format 2 since m7-fbcensus20afix1; a table of format 1 is refused) are read by `tools/pc/vk_fbcensus.py` (`docs/commands/pc.md`; `docs/design-2.0/renderer-plan.md`, "Framebuffer census").

**`--press-file FILE`** (repeatable; `m7-jevpc`) reads presses from a press script, the file `tools/pc/pressscript.py` writes and `jev_play.py` leaves behind: one `MOMENT BUTTON[+BUTTON...][,HOLD]` a line, two whitespace-separated words, `#` comments, blank lines, `\r` and tabs accepted, a line of at most 1,022 characters. The parser and the rendering are `--press`'s (`pc_pad_script_add_file` hands each line to `pc_pad_script_add`), so the numbering rules are the same: **a file's presses are numbered where the option stands among the `--press` options, in the order given on the command line** (`--press A --press-file F --press B` is presses 1, 2..n+1, n+2: the choice made for `m7-jevpc`; mixing is allowed, not refused). A bad line, an unreadable file or a script over the bound is `pc_game: setup error: --press-file FILE: line N ...` (exit 2) and **none** of that file's presses are kept (a rollback to the count before the file). `--press-file` is refused with `--window`, like `--press`. The Redux side of the bound: `redux/frame_probe.lua` and `redux/jev_probe.lua` have no count limit, but get the presses through one environment string (`MML_FRAME_PRESS`, `MML_JEV_PRESS`, `tools/pc/pressscript.press_env`), which Linux caps at 131,072 bytes (`MAX_ARG_STRLEN`): about 4,200 presses at 29 bytes (the user's 172-press route is 5 KB). `jev_run.run_probe` refuses a longer script before it starts Redux, with that said (`SetupError`, exit 2).
`game_run.py --press MOMENT BUTTON[,HOLD]`, `--press-file FILE` and `--trace-state` pass them on (the options keep the order given; a file after `--` is expanded for the summary too); `make pc-game PRESS="cd:9+400 START" TRACE=1` (one press from `make`; several: `game_run.py` or `--` arguments).

*The frame bound of a scripted run.* (A script from `--press-file` counts like the presses given one by one: the bound comes from its last press. A route of 3,262 passes with 172 presses runs in about 1 s.) The default bound of `game_run.py` is 600 passes, which ends a run long before the title (`cd:9+400` is pass 3819), so a run with presses and no `--frames`
of its own (`FRAMES=N` in `make pc-game`) gets the bound that reaches its latest press: for `pass:P` the pass P + HOLD + 600, for a `cd:N+K` moment, whose pass nobody knows before the run,
6,000 passes (the New Game menu is up at pass 3820, the CROSS of the menu walk is pass 4119; the run takes about 4 s). A run that asks for pictures still has no bound and ends after the last one.
After the run `game_run.py` prints `pc-game: presses: all N went down`, or which never went down (the first 8 by number, then `; and N more`); one the frame bound cut off (an explicit `--frames` too small) is `pc-game: FAIL` (exit 1),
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

### Sound clock (D9 S6)

D9 step S6 (`docs/sound-d9-plan.md`; task `sndclock1`). Sound runs on the same virtual clock as everything else: there is no
second timeline and no host time. `src/pc/runtime/sound_clock.{h,c}` (the contract is in the header), the XA side in
`src/pc/cd/xa.{h,c}`. Nothing in the game installs a sink yet: with none (the default) no sound work happens and every earlier
test is unchanged.

**The timeline.** The clock's 9,000 ticks/s (`pc_cd_now()`), a vblank every 150 ticks. Output runs at 44,100 frames/s, which is
49/10 frames per tick, kept exactly: the frames due at tick t after the anchor are floor(t · 49 / 10) in `u64` (no float), each
render gets the whole-frame difference and the tenths (0..9) carry. One vblank = 735 frames, one virtual hour = 158,760,000.

**The hook order** (`clock.c`, `vblank()` and `pc_clock_advance`):
1. at each boundary the clock applies, `pc_sound_sync()` first: the frames up to that tick are rendered with the old state;
2. `pc_sound_vblank(enabled)`: the vblank is counted for the sequencer (or, suppressed, follows the mode below); a suppressed
   vblank stops here, as the counter, pad and callback do (A7);
3. the counter, the pad refresh, the observer (as before);
4. `pc_sound_vblank_cover()` as a run of the game's vblank callback starts, the callback, then `pc_sound_vblank_seq()`: one
   sequencer tick (`seq_tick`, `SsSetTickMode(1)`, once per vblank) for every enabled vblank the run covered, after a latched
   tick when one is due (LATCH below). A vblank that falls due inside the callback (a nested advance) is seen but not covered:
   its tick follows the re-run (A3). A vblank gets its tick whether or not the game set a callback;
5. at the end of each `pc_clock_advance`, `pc_sound_sync()` again.

An API event that changes the voices (a key-on, a register write; the libspu/libsnd HLE, S8/S9) calls `pc_sound_sync()` first;
`pc_sound_cd_input()` syncs before it hands frames over, so CD audio enters at the current frame.

**[A] choices** (unmeasured; the study's S2 probe would settle the first):
- The sequencer tick of a vblank whose callbacks are suppressed (`StopCallback`): **SKIP** (default, lost like the counter, pad
  and callback) or **LATCH** (`pc_sound_set_seq_suppressed`: one tick held, like the single `I_STAT` vblank bit, delivered after
  the callback of the first vblank after the stretch). The voices render through the stretch either way. **The latch rule:** a
  latched tick is delivered only by the post-hook (`pc_sound_vblank_seq`) of a callback run whose cover came after the latch
  was set. A latch set during the run being completed (a suppressed vblank nested in its callback) stays pending for the next
  run, so that run's own vblank still gets exactly one tick. Latches and covers draw numbers from one sequence (`held` = the
  oldest pending latch, `last_latch` the newest, `cover_gen` the last cover): the post-hook delivers when `held < cover_gen`,
  one tick for all the latches before its cover, and keeps those after it as one. A change of mode drops every pending latch
  (setting the mode it already has keeps them).
- `pc_clock_reset` (and `pc_sound_clock_reset` alone) drops every tick not yet given (owed to vblanks no callback run covered,
  and the covered one of a run in progress when called inside a callback) and every pending latch, and keeps the frame
  accumulator (anchor and remainder); `pc_sound_reset` restarts all of it at the current tick and keeps the sink.
- Time never runs back in the CD model; if it did, the accumulator re-anchors without rendering.

**XA into the sink** (the conversion since m7-sndxa1 r2; before it, linear interpolation of ours). `pc_xa_to_sound` (a
`PcXaRawFn`, `user` = a `PcXaResampler`) takes the decoder's output at 37,800 or 18,900 Hz, mono or stereo, before the volume
matrix; converts it to 44,100 Hz with **psx-spx's "25-point Zigzag Interpolation"** (CDROM format chapter: `Output37800Hz`, a
32-entry ring, a six-step counter, seven outputs per six inputs from `ZigZagInterpolate(p, Table1..Table7)`, 29 taps each,
`/8000h` per term, `MinMax`); the seven tables are written from the document's table in `src/pc/cd/xa.c`); applies `pc_xa_mix`
at the volumes `CdMix` last stored to each 44,100 Hz piece; and calls `pc_sound_cd_input`: no second volume step, no global
mono, and `pc_xaplay`'s own stream (SDL's resampler) is untouched. Pieces of at most 1,024 frames. After n frames at 37,800 Hz
from a reset the output count is floor(n / 6) · 7 (18,900 Hz: floor(2n / 6) · 7) whatever the burst sizes; a sector (2,016 or
4,032 frames per side) is a multiple of six, so a 37,800 Hz stereo sector gives 2,352 frames, as before. Other rates and channel
counts are dropped. Where psx-spx is silent:

- [A] one ring per output side; a mono sample goes into both, so mono gives left = right.
- [A] 18,900 Hz: each sample goes through `Output37800Hz` twice. psx-spx has no 18,900 Hz table or formula; it only
  guesses ("two-step theory") that the hardware filters, then interpolates, and that 18,900 Hz "has lower-pitch zigzag, and gets
  spread across about fifty 44100Hz samples". The doubled input does not reproduce that: an impulse spreads over 29 non-zero
  output frames (the selftest's 18,900 Hz vector), as at 37,800 Hz. A measured 18,900 Hz response would replace this; the
  game's XA in the door scene is 37,800 Hz (S15 figures below).
- [A] `/8000h` is a floor (an arithmetic shift by 15), per term, as the ADPCM `/64` in the decoder.
- [A] start-up (`pc_xa_resampler_reset`, at `pc_audio_install_xa`): rings zero, p = 0, sixstep = 6 (psx-spx: the counter is
  "uninitialized random" on power-up). Nothing is cleared at a rate change, a channel-mode change, a new file or channel, or a
  seek: the rings, p and the counter carry (psx-spx: a 900h-byte sector holds a multiple of six samples, so the counter is the
  same before and after a sector).
- [A] the volume matrix after the conversion: psx-spx resamples "the 37800Hz XA-ADPCM output" and gives ATV0..ATV3 as the
  CD's output volumes (CD-DA at 44,100 Hz goes through them too), but does not state the order. Both steps are linear, so the
  order shows only in rounding and saturation.
- The tables as published: each table's taps sum to 73E5h..741Dh, a DC gain of about 0.906 (−0.86 dB). psx-spx says its
  formula and table give "nearly correct results, but with small rounding errors in some cases"; kept as published, so a steady
  level plays about 9 % below the linear resampler's.

**What plugs in.** The sink (`PcSoundSink`, native state, C3) has three functions: `render(n)`, `cd_input(lr, n)`,
`seq_tick()`. `pc_game`'s sink is the S5 adapter in `src/pc/sdl/audio.c` ("Sound output (D9 S7)"): `render` =
`pc_spu_render` into the output, `cd_input` = `pc_spu_cd_input`, `seq_tick` = `pc_snd_seq_tick()`, the libsnd HLE's per-tick
sequencer pass. S7 (SDL stream or WAV file) takes the frames `render` produced; it paces nothing, the virtual clock decides how
many frames exist.

**Tests** (`pc_selftest`): `sound_clock_test.c` (the hour at four granularities, 735 per vblank, the carry across a clock reset,
the hook order, a sync before an event, the suppressed modes, nested vblanks) and `xa_resample_test.c` (the impulse
responses at 37,800 Hz stereo and 18,900 Hz mono worked by hand from psx-spx's table rows, a saturation through `MinMax`, 1 s at
both rates, odd-length bursts equal to one burst, mono equal to stereo with left = right, the [A] carry across a rate change, the
path into `cd_input` with `CdMix` applied after the conversion); `audio_sink_test.c` sends one synthetic sector per rate and
channel mode through the sink `pc_audio_install_xa` installs and checks the drained frames against
`tools/pc/xa_zigzag_ref.py sink`, a separate reading of the same psx-spx text with its own copy of the table. Synthetic signals
only.

### Sound output (D9 S7)

D9 step S7 (`docs/sound-d9-plan.md`; task `sndsdl1`). The S6 sink gets its first user: `pc_game`'s sound output, one 44,100 Hz
s16 stereo stream with two optional destinations. `src/pc/sdl/audio.{h,c}` (the sink and the SDL3 device stream; the contract
is in the header) and `src/pc/runtime/wav_out.{h,c}` (the WAV writer, SDL-free).

**Options** (`pc_game`; `docs/commands.md`, the `make pc-game` row):
- `--audio-wav FILE`: the frames go to a WAV. FILE follows `--ramhash`'s path rule (`outpath.h`): under `<root>/build` (a
  relative name is relative to the root), no symbolic link in its directory, not a temporary file's name, an existing file a
  plain file with one link; it is checked together with the run's other outputs (never a card's file or a `--ramhash`/
  `--ramlines` result). All outputs of a run (RAM hash, WAV, flicker log, Jev log and its RAM dumps, `--spu-snaps`' files, pictures,
  `--perf-log`, cards, the player's settings) are compared in one place, `check_outputs` in `pc_main.c`, before any is opened: two that
  would be one file are a setup error, exit 2, and the file keeps its contents. A new output option is added there. A refused or uncreatable FILE is `pc_game: setup error: --audio-wav: ...`, exit 2, before the game starts.
- `--spu-snaps LIST DIR` (D9 S20): at the sequencer tick of each listed vblank (`A,B-C`, at most 512) the reverb work area goes
  to `DIR/spuram-V.bin` and one line (buffer address, the unit's frame, `vLOUT`/`vROUT`, EON, SPUCNT, mBASE) to `DIR/snaps.txt`;
  DIR must exist under `build/`. Read only (sound, clock and game unchanged); needs a sink (a WAV or the device), else a setup
  error. The comparison: `tools/pc/reverb_area.py` (`docs/sound-d9-reverb.md`, "Work area: native against R3").
- `--window` opens the SDL3 audio device (default playback device; `SDL_AUDIO_DRIVER` picks the driver) unless `--no-audio`.
  A device that cannot be opened is one warning line and the run goes on without it: with no WAV either, on the null output
  (as `--no-audio`), so the sequencer still ticks and `SsIsEos` turns (P19, m7-pcplay10: before, no sink was installed and
  GAME OVER waited forever at main state 9 step 4). **A headless run never opens a device.**
- With neither a WAV nor a device asked for (a headless run without `--no-audio`) no sink is installed and the sound clock does no
  work (S6's default): the sequencer never ticks, so a death's GAME OVER never ends (P19); automated runs pass `--no-audio`.

**Timeline.** Installed before the first vblank, after `pc_sound_reset()`, so the frames put are exactly floor(t · 49 / 10) of
the run's ticks (735 a vblank). The output paces nothing: the virtual clock decides how many frames exist, and a put never
blocks. At exit (any `exit()`, after the window closes, before SDL shuts down) one line on stderr:
`pc_game: audio: F frames over T ticks from tick A (V vblanks); WAV data B bytes; device D frames, X dropped; xa_to_sink S (N
without a sink, O filtered out), K decoded (Y frames), R reserved; CD in C frames, cd_dropped E` (the XA part since S15, below).

**The phase** [P]. The vblank grid is fixed by the CD model's time, not by the install: `pc_clock_reset()` puts the first
boundary at the next multiple of 150 ticks after `pc_cd_now()`, and the start-up before it has already moved the CD model's
time. The install tick A is printed so the phase is explicit: A mod 150 = p, and the first vblank comes 150 − p ticks after the
install. A `--frames N` run stops inside a vblank interval (the frame bound fires part-way through it, after a tail of q ticks),
so the data is never a whole number of vblanks: T = (150 − p) + (V − 1) · 150 + q = 150 · V − (p − q), F = floor(T · 49 / 10),
B = 4 · F, file = B + 44. For the US disc with card `a_s2.mcd`, headless (`--cue disks/us/MML.cue --card1 build/pc/cards/a_s2.mcd
--card1-scratch --frames N --audio-wav build/p3-N.wav`), A = 27,331 (p = 31) and q = 23 in every run, and V = 2N + 7, so
T = 300N + 1,042, F = 1,470N + 5,105, B = 5,880N + 20,420. Measured (sndsdl1-r2): N = 300 gives 446,105 frames, 91,042 ticks,
607 vblanks, 1,784,420 data bytes, a 1,784,464-byte file; N = 600 gives 887,105 / 181,042 / 1,207 / 3,548,420 / 3,548,464 (so
181,042 = 1,207 · 150 − 8 with 8 = p − q); N = 1,000 gives 1,475,105 / 301,042 / 2,007 / 5,900,420 / 5,900,464.

**The WAV** [P]: the canonical 44-byte RIFF/WAVE header (PCM format 1, 2 channels, 44,100 Hz, 16 bits, block align 4, byte rate
176,400; built byte by byte, little-endian on any host), then the frames as interleaved left/right s16. Both sizes (RIFF at
offset 4 = 36 + data, data at offset 40) are rewritten after every write and once more on close. Each chunk is appended first,
then its byte count is published as the committed size (an atomic), then the header is rewritten from it (`pwrite`): the header
always describes a prefix of whole, fully written frames. Bytes past the committed size (an append the program ended in) are
allowed; a reader stops at the data size. Covered ends: `exit()` (the close, via `atexit`); SIGINT, SIGTERM and SIGHUP (the card
host's handler runs the async-signal-safe signal finalizers, `finalizer.h`, before the default action); `ps1_fatal` and the
closure's stubs (the finalizers run before their `abort()`). **Not covered:** SIGKILL, a power loss (no `fsync`), a plain `abort()`
or `assert` elsewhere and the crash signals (SIGSEGV, SIGBUS, ...): the header then holds the size of the last rewrite, still a
prefix of whole frames. [A] SIGABRT is not caught: the deliberate aborts run the finalizers themselves. Sizes are `u32`: the data stops at 0xFFFFFFD8 bytes
(the largest whole-frame size whose RIFF size fits; about 6.8 h), the frames that fit written, one message. A write error (a
full disk) is one message and stops the WAV; the game runs on, and the close reports it (`-1`).

**The device** [A]: an `SDL_AudioStream` on the default playback device, 44,100 Hz s16 stereo. The game thread and the device
share one lock-free single-producer/single-consumer ring (C11 atomics, no mutex) of `PC_AUDIO_QUEUE_CAP_FRAMES` = 4,410 frames
(100 ms). The game thread writes into it; the consumer is SDL's stream callback on SDL's audio thread, which takes what the
device asks for (a dry ring: SDL plays silence). Chosen over a pump thread of ours: SDL already runs a thread that knows how much
it needs. A put never blocks and never calls SDL audio; it adds what fits and **drops the newest** frames beyond it (counted,
`dropped`): the queued audio stays continuous and the latency bounded. The WAV is written before the ring and always gets every
frame. A stream that refuses frames in the callback only raises a flag: the game thread reports it once and drops from then on;
the stream is destroyed at close, never in the callback. While a device is open and has not failed, frames put = frames the
device took + queued + dropped.

**The S5 adapter** (task `snds5adapt1`) is the sink's three functions in `audio.c`; the byte counts, the WAV length rule and
the ring are unchanged:
- `render(n)`: `pc_spu_render` in pieces of `AUDIO_CHUNK_FRAMES`, each put as it is mixed (`pc_audio_put`).
- `cd_input(lr, n)`: `pc_spu_cd_input` at the SPU's own CD volume, read back with `pc_spu_cd_volume` (`spu.h`) and passed
  unchanged; the frames the SPU's CD queue (18,816, two sectors of the slowest XA stream: m7-sndxadrop1, "XA into the CD queue" below) refuses are counted in `cd_dropped`. **The CD volume** (AVOLL/AVOLR) is the
  one the game sets with `SsSetSerialVol(0, l, r)` (S8, `libspu1`: `libsnd.c`, the 0..7Fh level scaled to 0..7FFFh, [A]); 0/0
  after `pc_spu_reset` (psx-spx gives the register no reset value), so XA is silent until the game's first call. The old
  default (`PC_AUDIO_CD_VOL_DEFAULT`, `pc_audio_set_cd_volume`) is gone.
- `seq_tick()`: `pc_snd_seq_tick()`, once per sound tick in the S6 order, **after** the render of the interval that ends at that
  vblank (`clock.c`: sync, cover, the callback, then the sequencer). The rendered interval is time before the vblank; a tick at
  the vblank changes the voices from then on, so what it keys on sounds from the next interval's first frame and never reaches
  back into frames already put. `audio.c` is its only caller in `pc_game` (`pc_sndtest` drives it directly).

**XA in `pc_game`** (D9 S15, task `sndxa1`). `pc_audio_install_xa` (`audio.h`), called by `pc_main.c` right after
`pc_audio_install` (so only when there is an output; otherwise the drive's default sink counts and drops the sectors as before),
installs the output's own `PcXaSink` as the drive's XA sink: `raw` = `pc_xa_to_sound` with the output's own `PcXaResampler`,
no `out` (since sndxa1 r2). The chain is the drive's routing (Setmode bit 6 and the filter, "CD layer") -> the decoder -> psx-spx's
zigzag conversion to 44,100 Hz ("XA into the sink" above) -> `pc_xa_mix` at the `CdMix` volumes -> `pc_sound_cd_input` -> this
sink's `cd_input`: the SPU's CD FIFO at the SPU's CD volume
(`SsSetSerialVol`). That is psx-spx's path for CD audio (the CD-ROM's audio volume matrix, then the SPU's CD Audio Input Volume,
1F801DB0h); no other level is applied. [A] the SPU's CD Audio Enable (SPUCNT bit 0) is not modelled, so the CD input always mixes:
the game's one `SsSetSerialAttr(0, 0, 1)` (start-up, `Sound_init`) turns the CD mix on and nothing turns it off. `pc_audio_close`
puts the default sink back before it frees the output. The exit line's XA part: `xa_to_sink` and its parts are the drive's counters
(`pc_cd_get_stats`, since the last `CdInit`), "decoded" and "reserved" the sink's, "CD in" the frames offered to the SPU's CD FIFO and
`cd_dropped` the refused ones. `pc_xaplay` keeps its own stream (SDL's resampler); `pc_xacheck` and `pc_xatest` are unchanged.

Measured (sndxa1, local headless runs, US disc, `tools/pc/game_run.py --frames 5600 --press cd:9+400 START --press cd:9+700 START
-- --audio-wav ...`): `xa_to_sink 2763 (0 without a sink, 16921 filtered out), 2763 decoded (5570208 frames), 0 reserved; CD in
6498576 frames, cd_dropped 0` (6,498,576 = 5,570,208 x 7 / 6). The same run without the sink has the same frames, ticks and vblanks
(8,237,105 / 1,681,042 / 11,207) and `2763 without a sink`. Its WAV against this one, per vblank of 735 frames from the install: XA
sounds in vblanks 456..6,596 (before the title) and 8,598..11,205 (after New Game, through the door scene to the run's end). The
door scene (`door-pre` `cd:12+940` at vblank 10,405 to `door-end` `cd:12+1010` at 10,545) has XA in all 141 vblanks (RMS 715 with
it, peak 2,778, 49 without; r1's linear resampler gave 788: the zigzag tables' DC gain, about 0.906, "XA into the sink"; the exit
line's counts are the same with both resamplers, re-run sndxa1 r2), and runs stopped there count `xa_to_sink` 2,513 and 2,557: 44 sectors in 140 vblanks, one 37,800 Hz stereo stream
at double speed (18.75 sectors a second). S22's comparison is recorded in `docs/sound-d9-xa.md`: command-to-onset start PASS +9.804 samples native later against marked interpreter Redux (294-sample sector), drive path only; scene-to-command scheduling untested (±1 vblank), and original dynarec command timing unmeasured. sndxa4 compensated level PASS 732/732 RMS channel-windows and 42/42 bands, superseding the original fixed-anchor 604/732: Redux's CD delivery cadence inserts about 59 ppm of silent packet-boundary frames. Native follows the documented model, no sink change; the reference cadence difference is acknowledged below. Full scene-start acceptance remains unproved.

**Test** (`pc_selftest`, `audio_sink_test.c`, `test_xa`; synthetic): after `pc_audio_install` + `pc_audio_install_xa` the drive
holds `pc_xa_sink_sector` (`pc_cd_get_xa_sink`, a test getter); four hand-built sectors, one per rate and channel mode (37,800 /
18,900 Hz, stereo / mono; every unit header 02h, the nibbles from two formulas: a varying signal), each given to that sink as the
drive gives it, are decoded (2,016 or 4,032 frames), offered to the SPU (2,352 / 4,704 / 4,704 / 9,408 frames, all taken: until
m7-sndxadrop1 the 4,096-frame CD queue refused 0 / 608 / 608 / 5,312 of them) and play, at CD volume 7FFFh and main volume 3FFFh, as `tools/pc/xa_zigzag_ref.py sink`
computes (frames 1,000..1,007 and an FNV-1a 32 of the 2,205 drained frames); the close restores the default sink; no output installs
nothing. (Until sndxa1 r2 a constant-sample sector with the linear resampler's levels.) Hand mutants killed: a close that keeps
the sink, a sink with no `out` (r1); r2: a sink with no `raw` (20 checks fail), `/8000h` as a truncation (11), sixstep starting at
5 (15), `CdMix` left out after the conversion (1, `xa_resample_test.c`'s swapped impulse).

**XA into the CD queue** (task `m7-sndxadrop1`, 2026-11-10). The sink hands all of a sector's 44,100 Hz frames to the SPU's CD
queue at the moment the drive delivers the sector; psx-spx's drive decodes the sector into its own buffer and plays it out over the
sector's time. So the queue has to take a whole sector on top of what is left of the one before. A sector gives 2,352 frames
(37,800 Hz stereo), 4,704 (37,800 Hz mono or 18,900 Hz stereo) or 9,408 (18,900 Hz mono: 4,032 samples, each twice through the
7/6 conversion). The queue held 4,096 frames, so every sector of the three slower kinds lost its tail: 608 or 5,312 frames. The
game-over listening route found it: its 308,096 refused frames were 58 sectors of 18,900 Hz mono (file 1, channels 0..5, coding
04h, one sector in 32 at double speed, LBA 49,171 on), from vblank 9,450 to 12,461 (58 x 5,312 = 308,096 exactly, so the
START at pass 4,400, the earlier candidate, plays no part). A sector came every 1,920 ticks, which is 9,408 frames of time, so the
rate was right; only the queue was too small. The fix is [A] `PC_SPU_CD_FIFO_FRAMES` 18,816 (`spu.h`, two of the largest sectors;
`audio.c` checks it against `xa.h` at compile time). A queue that never filled behaves as before, so only output that dropped
frames changes. Nothing paces the game, and virtual time is unchanged. A full queue still refuses frames and counts them in
`cd_dropped`. Test (`pc_selftest`, `audio_sink_test.c`, `test_xa_slow_stream`): 8 synthetic 18,900 Hz mono sectors through the
installed sink at the drive's spacing. Each is taken whole (the queue holds 9,408 frames after each one), the queue is empty again
when the next falls due, and each interval renders 9,408 frames. The first 2,205 frames match `xa_cases[3]`, and nothing is
dropped. Then two sectors at one instant fill the queue exactly with no refusal, and a third is refused whole (9,408 counted). Hand
mutants killed: the queue back to 4,096 (19 checks fail, 6 of them in the new case) and refusals left uncounted (3).
`tools/pc/xa_zigzag_ref.py sink` uses the same queue size; `pc_sputest`'s ring test is now written in terms of the size. Not
compared with Redux: no capture covers this stretch.

Reverb: `docs/sound-d9-reverb.md` (S14; not yet measured against Redux). Since S8 the game's `SsSetMVol` sets the main volume and `SsSetSerialVol` the
CD volume, and `SpuSetKeyOnWithAttr` keys its direct sounds (`libspu.c`): a headless `--audio-wav` run to the title and the menu
(`libspu1`, 6,000 passes, local, the WAV not kept) is silent through the boot and the logos and sounds from the title's start
(~114 s of virtual time) through the menu. Since S15 the XA streams sound too ("XA in `pc_game`" above: from vblank 456).

**Tests of the adapter** (`pc_selftest`, `src/pc/selftest/audio_sink_test.c`; synthetic): a keyed voice through the clock and
the sink is non-zero and bit-exact against `pc_spu_render` run directly, 735 × 4 bytes a vblank; no voice gives all zero and
put = drained + dropped + queued over an overfilled ring; CD input is muted at the default and at 4000h/2000h plays at the
level worked by hand (499, −250 after the main volume), the refused frames counted; the sequencer's own tick count at each
event equals `pc_sound_seq_ticks()` and the frames put by then (the swapped order fails).

**Tests** (`pc_selftest`, `src/pc/selftest/audio_out_test.c`; synthetic, files under `build/selftest-audio/`, removed after):
the header's 44 bytes for a given size, literally, and the clamp; the length after 60 vblanks of the sound clock and after an
irregular pattern of clock steps (data = floor(ticks · 49 / 10) · 4, the frames read back); the sizes patched on close; an
injected write error (the run goes on, `frames_in` keeps growing, the close reports it) and a small limit (whole frames);
the path rule (good relative and absolute names; `../`, `build/../`, outside `build/`, a trailing slash and a symlinked
directory refused); the device cap on SDL's dummy driver with the device paused (200 puts never block, the queue never passes
the cap, the drops add up); the ring under contention (a counted ramp put by the game thread while a consumer thread drains it:
the frames taken come in order, their sum is the sum of the frames the puts accepted, the counters add up, and both the take and
the drop paths ran); the real callback
(an unpaused dummy device fed a vblank at a time: no put waits, the callback takes frames, the counters add up); the ends, each
in a forked child (SIGTERM after a publish, SIGTERM before an append, `ps1_fatal` after a publish: the header holds exactly the
committed size, 16,096, 12,000 and 16,096 bytes, whole frames, and the file holds at least that plus 44). The selftest links `libpcsdl.a`, `libpcrt.a` and `libgame.a` and is built with `PC_REPO_ROOT`.

### Output timing (D9 S17)

D9 step S17 (`docs/sound-d9-plan.md`; task `sndsdl2`). **The rule** (the user, 2026-11-10): "Audio should slow down if the game
slows down. The player shouldn't have the audio drop if the game slows." The game's virtual time stays exact (735 frames a vblank
into the sink, S6) and nothing paces the game; the device plays what the game produced at the speed the game produced it. That is
what emulators call dynamic rate control: the device side resamples the ring by a ratio r (input frames per device frame) that
follows the ring's fill level. A slow game gives slower, lower audio instead of gaps; a short hitch is absorbed by the prefill.
All of it is in the output stage (`src/pc/sdl/audio.c`, the device side of the ring): the sink, the ring's producer side and the
WAV are unchanged, so `--audio-wav` and every headless run are bit-identical to before (a headless run opens no device and runs no
controller).

**Before.** A slow vblank under `--window` (`video.c` restarts its 60 Hz interval from now when it runs late) let the device run
dry: SDL played silence in the middle of the sound, uncounted. Section (e) of the plan.

**The design** [A] (the figures chosen by a simulation of the producer's 735-frame bursts against 1,024-frame device pulls with
timing jitter, host/device clock drift of ±0.2 %, slow stretches of 25, 50 and 90 % and stalls; then checked by the selftest and
the measured runs below):
- **Where.** The SDL stream callback (SDL's audio thread) runs the controller and the resampler; the game thread never waits and
  never calls SDL audio, as before. The ring's single-producer/single-consumer rule is kept: the consumer takes whole input frames
  off the ring (`tail` is still the frames the device took) into a 4-frame history of its own.
- **The resampler.** 4-point cubic Hermite (Catmull-Rom) interpolation per channel at the fractional read position, the result
  rounded and clamped to s16. At r = 1 and phase 0 it returns the input frame itself.
- **The target and the prefill.** The controller holds the ring's **trough** (the lowest fill over a window, not the mean: the
  fill is a sawtooth of the game's 735-frame bursts against the device's pulls, and its minimum is the margin that matters) at a
  target T: default **2,940 frames (4 vblanks, 66.7 ms)**. Playing starts (and restarts after a stall) when the ring holds the
  **prefill, T + 1,470 frames** (6 vblanks, 100 ms; with T + 735 the start's trough sat below T and the start's swing lasted 3.3 s
  outside ±0.5 % in the simulation, 1.1 s with T + 1,470); until then the device gets silence. The mean fill, the latency the ring
  adds, comes out at about T + 900 frames (the sawtooth's half height); the device's own buffer comes on top.
- **The latency option.** `pc_game --audio-latency MS` (with `--window` and its device; 20 to 180; without it T = 2,940) sets
  T = MS × 44.1 frames (rounded down). A lower
  value means less latency and less room for a hitch: the simulation at T = 1,470 (33 ms) gave ramped stalls at a 50 % slowdown.
- **The control law**, once per block of 128 device frames (2.9 ms; the device's request is split into blocks, so the response
  does not depend on SDL's request size): with fill = frames on the ring, the long trough L = the lowest fill at the last 64 block
  starts (8,192 device frames, 186 ms) and the short trough S = the lowest of the last 17 (2,176 frames, 49 ms), the errors are
  eL = (L − T) / T and eS = (S − T) / T. The gentle part acts on eL; the steep part only when eS leaves the band −0.4..+1.0
  (x = eS + 0.4 below it, eS − 1.0 above it, else 0). An integrator I, the learned rate, moves by (0.1 × eL + 4 × x) × the block's
  seconds (the eL term only once the long window is full) and stays in the bounds; r = I + 0.05 × eL + 1.0 × x, clamped to the
  bounds. At full speed only the gentle part acts and r stays within about ±0.5 % of the game's rate over the device's (the
  device's clock is never exactly the host's: SDL's dummy driver runs 0.45 to 0.55 % fast, so there r settles near 0.995; a
  simulation with equal clocks: 0.995..1.004); a slowdown
  drops the short trough out of the band and the steep part follows it within about 0.1 s; the integrator then holds the new
  rate (the simulation's 25 % slow stretch settles at r = 0.796..0.803, 1 / 1.25 = 0.8) with the trough back at T.
- **The bounds: r from 0.5 to 1.05.** Down to half speed (one octave lower) the audio slows with the game. Up to 5 % fast: enough
  for clock drift (host vs device, typically under 0.1 %) and for draining the refill after a slow stretch ends.
- **Below the lower bound** (a long stall: a paused or dragged window, a breakpoint, a game slower than half speed): when a block
  starts with fewer than **408 frames** on the ring, the output fades out over **256 device frames** (5.8 ms, linear; the
  watermark leaves the fade its frames at the highest ratio), then plays silence until the ring holds the prefill again, then
  fades in over 256 frames with I reset to 1 and the windows cleared. That is a **stall**: counted, with the silent device frames.
  Silence is right there; the ramps keep it free of clicks. A game slower than half speed gets cycles of slowed audio and short
  ramped silences.
- **A game faster than the device** (the device's clock slow, or the ring refilling after a slow stretch): the same control
  speeds up to 1.05. Beyond that the ring fills to its **cap, 4 × T** (default 11,760 frames, 267 ms), and the put drops the
  newest frames as before (counted, `dropped`). `--window` paces the game at 60 vblanks a second, so only drift and a refill reach
  this path; a headless run has no device and no ring.
- **An underrun** is a device frame the resampler needed an input frame for and the ring had none, outside a fade (the sound would
  stop with a click). The watermark makes it impossible by construction; it is counted so the measured runs prove it.

**The exit line** is unchanged; when a device was opened a second line follows: `pc_game: audio: output: underruns U, stalls S
(G silent frames), ratio MIN..MAX mean M (steady A..B; O ms outside 1 +-0.5 %), latency target T ms, fill mean F ms, max X ms
(P frames played)`. Over the playing blocks: the ratio's minimum, maximum and mean (with no stall, the game's rate over the
device's); the steady band, the ratio's minimum and maximum over the blocks 10 s or more after the last (re)start (past the start's
swing); the device time played at a ratio below 0.995 or above 1.005; the fill at the blocks' starts. Silent frames are the
stalls' (the start's prefill is not counted). An underrun also fades out and counts as a stall.

**The measured-run hook.** `pc_game --test-late FIRST:COUNT:US` (with `--window`; up to 4 times) makes each of the vblanks FIRST
to FIRST + COUNT − 1 of the window's pacing US microseconds late (`video.c`, `pc_video_set_late`: after the interval's sleep it
sleeps US more and the next interval starts that much later, as a slow game would; overlapping entries add up): every vblank 25 %
late for 10 s is `--test-late 1800:600:4167`, a 2-second stall `--test-late 1800:1:2000000`. It moves no virtual time and changes
no frame: it is the measurement's stand-in for a slow host. Not with a headless run (usage error, exit 2).

**Tests** (`pc_selftest`, `audio_sink_test.c`; deterministic: `pc_audio_test_open_drc` gives an output with the ring and the
device side but no device, and `pc_audio_test_pull` does the callback's work for one request; the game puts a vblank every P
device frames and the device pulls 1,024 at a time, on one timeline of device frames, no clock; the game's frames are one constant
value, which the resampler returns exactly at any ratio, so any other device frame of a played stretch is a gap or a fade):
`test_drc_prefill` (silence and no counter moves until the ring holds the prefill, 4,410 frames, then a monotone fade in over 256
frames to the exact value; the first block's ratio 1.025 = 1 + 0.05 × 0.5; frames put = taken + queued + dropped; the target
clamped to 882..7,938), `test_drc_cubic` (a step from 4,000 to 8,000 rings under 4,000 and over 8,000: the cubic, not a linear
interpolation), `test_drc_step` (full speed: no frame off the value, ratio within ±0.5 % after the start, steady band and mean at
1 ± 0.1 %; every vblank 25 % late: no gap, no stall, no underrun, the ratio above 0.6 in the first 3 s and 0.78..0.82 over the
last 7 s, mean 0.795..0.805 and the fill's mean back at the target over the last 2 s; full speed again: nothing dropped, the fill
under the cap, back to ±0.5 %; the game 3 % fast: 1.02..1.04, nothing dropped, the fill at the target; 20 % fast: the ratio at its
bound 1.05 and the cap drops the newest), `test_drc_stall` (the game stops: a fade out from the value to 0 over 256 frames, then
silence, one stall, no underrun, the silent frames counted; it comes back: one fade in, the value again, still one stall; a game
at 40 %, under the bound: stalls and the ratio at 0.5, no underrun; with the watermark taken away (`pc_audio_test_set_watermark`)
the ring runs dry while playing: one underrun, counted, and a fade). Hand mutants killed: the ratio fixed at 1 (11 checks fail), no
steep part (11), no gentle integrator (2), no watermark (3), no fades (3), the prefill = T (7), the underrun not counted (1), a
linear interpolation (1).

**Measured** (2026-11-10, `SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy`, `tools/pc/game_run.py ... -- --window`, title and
attract demo, default target): **10 minutes at full speed** (`--frames 18000`, 36,007 vblanks): 0 underruns, 0 stalls, 0 dropped;
ratio 0.9857..1.0349 over the whole run (the start's swing), steady band 0.9857..1.0030, mean 0.9943 (the dummy driver's clock
runs 0.55 % fast against the pacing: device 44,289 frames/s, game 44,088; so the "outside 1 ±0.5 %" time is most of the run);
fill mean 84.2 ms, max 113.2 ms. **Every vblank 25 % late for 10 s** (`--test-late 1800:600:4167`): 0 underruns, 0 stalls,
0 dropped; the game's rate falls to about 35,300 frames/s (0.797 of the device's) and the ratio, after a swing down to 0.6685 in
the first second, holds 0.79..0.81 from 3 s into the stretch to its end; when the game is back at full speed the ratio sits at
its bound 1.05 for about 2 s (fill max 176.6 ms, under the cap) and is back near 1 within 5 s. **A 2-second stall**
(`--test-late 1800:1:2000000`): 0 underruns, 1 stall with 88,960 silent frames (2.02 s), ratio minimum 0.5 (the bound, before
the fade out), nothing dropped.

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
| `src/pc/psyq/libkernel.c` | `OpenTh`, `ChangeTh`, `CloseTh`, `EnterCriticalSection`, `ExitCriticalSection`, `OpenEvent`, `EnableEvent`, `DisableEvent`, `CloseEvent`, `TestEvent`, `DeliverEvent`, `UnDeliverEvent`, `pc_kernel_undeliver_internal` and `pc_kernel_init` (prototypes in `include/psyq/libapi.h`, written from the game's use and psx-spx, no Sony header; `OpenEvent`, `EnableEvent`, `ChangeTh` and the critical sections have exactly the types the `decomp` branch's header gives them, so the merge is a textual conflict only) |
| `include/memmap.h` | `PS1_KVAR_PCB` (0x108), `PS1_KVAR_TCB` (0x110): offsets into `ps1ram` (KUSEG), and `PS1_KERNEL_BLOCK`; `include/psyq/libapi.h` also has `TH_HANDLE(n)`, the thread handle encoding |
| `src/pc/threadtest/threadtest.c` | `pc_threadtest`, `make pc-test` and `make pc-san-test` |

### Threads: coroutines

The game's threads are a cooperative scheduler: one scheduler thread (the program's main thread, handle `0xFF000000`) and at most two more contexts (`0xFF000001` the task slot, `0xFF000002` the CD helper); a task runs until it calls `ChangeTh(main)`, there is no switch between two tasks and none
from library code, `ChangeTh` returns 1 on both sides (measured: 282 calls at boot, 618 up to the menu). One round trip per game frame. So any coroutine mechanism does, and the choice is about sanitizers and portability, not speed (ucontext 318 ns per switch, 614 ns with the ASan annotations, at about
300 switches per second of game time). D-M7: ucontext behind `pc_coro`.

- `OpenTh(entry, sp, gp)` makes a suspended coroutine (256 KiB `mmap` stack, a guard page below it) and returns the lowest free handle `0xFF000001..3`; the PS1 `sp` and `gp` are recorded in the TCB (+0x7C, +0x78) and never used. A restart (`CloseTh` then `OpenTh` on the same slot) gets the same handle
  again [A: the lowest free slot; the real kernel's table is small, 4 here]. A fifth thread (a fourth task) is a loud failure. Handles are `TH_HANDLE(n)`. `OpenTh` changes only the fields it owns (status, gp, sp) and `CloseTh` only the status: SR, which the scheduler writes before it opens any thread, stays across opens, switches, closes and reopens.
- `ChangeTh(h)` switches to `h`, returns 1 when this thread is resumed ([M] on the BIOS Redux loaded, probably SCPH-7001, both sides); to the running thread it does nothing. The first run of a thread starts its entry from the top; an entry that returns is a loud failure.
- `CloseTh(h)` frees a thread and returns 1; the main thread cannot be closed. A thread suspended mid-function is destroyed without unwinding (the restart pattern abandons one that way: the game's `Thread_request_reopen` yields and never comes back), its stack just freed.
  **A thread may close itself** (`Thread_exit`: slot state 0, `EnterCriticalSection`, `CloseTh` on its own handle, `ExitCriticalSection`, `ChangeTh` to the main thread; the fade task and the stage-load task end this way). Facts: [psx-spx] ("BIOS Thread Functions") `CloseTh` marks the TCB free and nothing more, and returns 1, also for a handle that is already closed; [M] on **the BIOS Redux loaded** (probably the retail SCPH-7001, not recorded: "Which BIOS Redux runs" in `docs/emulator.md`; a passive probe in the boot smoke, scratch only, on the game's own calls: 6 self-closes of thread 2 between frames 1921 and 2787) `CloseTh` on the running thread returns 1, the TCB's status word is 0x1000 (free) at once, and word 0 of the PCB (the running thread's TCB) still names the closed TCB until the `ChangeTh`, which is the next kernel call; the closed slot is not reopened between the two. The status word of a not-running thread's TCB is free right after `CloseTh` as well ([psx-spx]: the TCB is marked free), and the return value 1 there is [psx-spx] too (only the self-close return was measured, on Redux's BIOS). The sequence the game uses, self-close then `ChangeTh` away, is supported. [A] (not observed, conservative): an `OpenTh` between the self-close and the `ChangeTh` would pick the closed running thread's TCB (lowest free), and on the real kernel the `ChangeTh` then saves the old context over the thread just opened: undefined, so `OpenTh` stops loudly there (`would be reopened`); that reopen-before-switch is deliberately rejected. Two more loud stops are not evidence gaps: [psx-spx] `ChangeTh` on an unused or invalid handle crashes the real kernel (the stop is the HLE reporting a documented failure), and a repeated `CloseTh` on a handle already closed is, per psx-spx, a harmless call that returns 1; the HLE's abort there (`not an open thread`) is an **explicit HLE restriction**, stricter than the BIOS contract, because no game path closes a closed thread and one would be a bug in the port. On the PC the slot is free at once the same way (status 0x1000, `threads[]` entry cleared, `pc_kernel_current_thread()` and the PCB word keep the closed thread until the switch), but the coroutine keeps running: its stack cannot be freed under it. `pc_coro_destroy` on the running coroutine only marks it (`doomed`); the next `pc_coro_switch` away from it never returns, and the coroutine switched to frees it, right after its own swap returns or, for a thread's first run, at the start of the trampoline (`reap`). Under ASan the doomed switch is the terminal one (`__sanitizer_start_switch_fiber(NULL, ...)`, which frees the fake stack), so no `san_retire` is needed. A doomed coroutine cannot be switched to or destroyed again; the `atexit` walk still sees it until it is freed. After the switch the slot is free for `OpenTh` again and gets the same handle (a restart).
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
a loud failure. `UnDeliverEvent(class, spec)` (T3 of `docs/pc-card.md`) is the opposite: every *ready* flag-mode event of that class and spec becomes busy again (psx-spx: "undelivers all events that are enabled/ready, and that have mode=2000h, and that have the specified class and spec values"; no return value is documented), a busy, disabled, closed or callback-mode one is left; the card HLE makes these calls itself, through the vector for the software class and as `pc_kernel_undeliver_internal` (the same routine) for the hardware class ("T3: operation model and HLE"). `DeliverEvent(class, spec)` reaches every *busy* event of that class and spec: in callback mode (`0x1000`) the function is called if there is one and the event stays busy (a callback event is never ready; with a NULL function nothing happens); in flag mode (`0x2000`) it becomes ready; another mode value does nothing [A]. A disabled or ready event is left as it is. [A: the game does not exercise delivery before the memory-card screens.] With libspu stubbed nothing but the card HLE delivers, and on the boot rung the only delivery is `_bu_init`'s (the C boot function `Card_init` calls `InitCARD`,
`StartCARD` and `_bu_init`, which leave HW TIMEOUT or HW IOE ready in this table); no boot-rung code tests an event, so every `TestEvent` the game makes there returns 0 and the exception callback never runs: exactly what the boot rung needs. The memory-card HLE (`libcard.c`, T3) calls `DeliverEvent` and `UnDeliverEvent` inside each card call, at the tick of the call (instant timing: the clock is not moved and `TestEvent` needs no clock movement); the class/spec values are measured by `redux_libcard.py` ("Memory card", "Measured record").

### The kernel block

Two game functions read the BIOS kernel area (the only two `($zero)`-based accesses in the EXE): the slot set-up (`Thread_init_slots`) loads the word at KUSEG 0x110, reads the gp word of TCB 0 (+0x78) and writes the status word `0x40000404` at `base + 0xC0 * k + 0x94` for k = 1..4 (a loop counter that starts at 0 but an offset that starts at 0xC0: the main thread's SR is not written, and the fourth write lands one TCB *past* a 4-entry table; the loop does not tell the table size, the disc's `SYSTEM.CNF` names 4 TCBs); the exception callback
(`Debug_draw_crash_screen`) loads the word at 0x108, then word 0 of what that points to, and copies the 0xC0 bytes of that TCB (+0x88 and +0x98 are read). So: **0x108 holds the address of the process control block, whose word 0 is the running thread's TCB; 0x110 holds the address of the TCB table** (the study's
text said "0x110 follows the current thread": the asm shows it is the table base and stays put; the current thread is the PCB's word 0). On the PC both are words of `ps1ram` pointing into a block at `PS1_KERNEL_BLOCK` (0x80000800: inside the kernel area the Redux comparison masks, away from the BIOS vectors): a 0x10-byte
`PcPcb`, then 4 `PcTcb` of 0xC0 bytes and one reserved TCB-sized slot (`PC_KERNEL_BLOCK_SIZE`; the game's fourth SR write lands in it and nothing reads it back; `PS1_LAYOUT`; the offsets the game uses are asserted at compile time, the other field names are psx-spx's order and unread). `pc_kernel_init()` builds it (zero, the words, TCB 0 in use and current, the others free); the entry point calls it once before any game code,
nothing calls it from a constructor. `ChangeTh` writes the PCB's word 0. The TCBs' registers are not saved (the coroutine holds the context); only status, gp, sp and what the game writes there are meaningful, and the HLE keeps what the game wrote (SR above all: psx-spx has `OpenTh` leave SR alone and `CloseTh` only mark the TCB free). Free/in-use status words `0x1000`/`0x4000` are [A] (psx-spx).

### Measured record (kernel-call probe)

`tools/pc/redux_kernel.py` (`docs/emulator.md`, "Kernel-call probe"; M7 task 3) ran the boot smoke in PCSX-Redux (BIOS not recorded, probably SCPH-7001) with Exec breakpoints on the 56 kernel-call wrappers and library functions main uses (247 return sites; two runs, 9,069 calls each, identical). Thread calls per smoke state, `OpenTh / CloseTh / ChangeTh (to a task + back to the scheduler) / EnterCriticalSection`: LOGO 3 / 2 / 282 (141 + 141) / 15 (5 from game code, 10 from the library); MENU 5 / 4 / 618 (309 + 309) / 8; STAGE 2 / 2 / 92 (46 + 46) / 3; LIVE 1 / 2 / 594 (297 + 297) / 3. These are the study's A.1 numbers exactly (the study's "1 + 14" Enter split in LOGO differs only by where the line between game and library code is drawn). `ChangeTh` by return address: `0x80012d4c` x793 (scheduler to a task), `0x80012ebc` x783, `0x80012f10` x6, `0x80012f94` x4 (a task to the scheduler). The `OpenTh` handles are `0xFF000001` (tasks, entries `0x800131fc`, `0x80013420`, `0x800155a4`, stack `0x801fec00`) and `0xFF000002` (the CD helper, entry `0x80017e94`, stack `0x801ff400`). `ReturnFromException` is entered 2,198 / 3 / 1,739 / 87 / 1,581 times (LOGO / TITLE / MENU / STAGE / LIVE) and never returns to the caller; 9 calls never returned because their thread was restarted (the slot's next `OpenTh` cleared them), 2 `ChangeTh` calls were pending when the run ended.

**InitGeom, cold start (retires the [A] of DQB, ZSF3, ZSF4).** Passive: the registers at the call already held LOGO's values (OFX `0x01400000`, OFY `0x00F00000`, H `0x400`, DQA `0xFFFFF9E9`, DQB `0x01400000`, ZSF3 `0x155`, ZSF4 `0x100`); after it OFX 0, OFY 0, H `0x3E8`, DQA `0xFFFFEF9E`, the other three unchanged, SR `0x40020401` before and after. Active (`--poison-geom`: control registers 24..30 set to `0x5A5A0000 + i` at the entry): the call overwrote all seven with the HLE's values, DQB `0x01400000`, ZSF3 `0x155` and ZSF4 `0x100` included, and no other control register changed (poisoned run of the final tool: exit 0, `validate_log()` clean, 9069 calls, `main control` present; its calls, rungs, frames, `__main` counts and A.1 table equal the passive run's, only the poison fields and the extra `geom-natural` capture differ). **Verdict MATCH**: `libgte.c`'s `InitGeom` writes exactly what the original does; the three registers are measured, not assumed. (No change to `libgte.c`'s code; its comments now say [M].)

**`__main` (retires the [A] "no static constructors").** Between its entry and its return the original executes 2 instructions at 2 distinct pcs (`0x80067ff8`, `0x80067ffc`), enters no function and stores nothing to RAM (0 stores; 0 of 512 pages differ); a control window (from the return to the next kernel call) shows 1 store and 1 changed page, so the measurement can see a change. Static evidence agrees: `main.elf` has the sections `.main` and `.shl_slot` only, no ctor/dtor/init_array symbol, `main.map` and `main.ld` do not mention one, and crt0 (`__SN_ENTRY_POINT`, `0x80068000`) clears bss, calls `InitHeap` and then main's start function with no constructor loop. **The PC needs no constructor list.**

### Test

`pc_threadtest` (`make pc-test`, `make pc-san-test`; no SDL3, no game data; the facts are hand-coded from the study, no Redux log needed; it links `libgame.a` and `syms.ld` under `--gc-sections` (the game objects are built with `-ffunction-sections`, so only what the test names is kept) and runs the FUNCTIONAL `Thread_init_slots` itself after `pc_kernel_init()`: the four slots, SR in TCBs 1..4, the nine routine words, the running-slot word; the kernel variables are read through their KSEG0 alias, `ps1_to_host` aborts on the KUSEG address, which the test would catch): 1,000 scheduler/task round trips with an order counter and the return value 1 on both sides; the restart pattern (600 restarts through two entries, each starting from the top, a yield resuming where it
stopped, the same handle every time, nothing running after the abandon; frames that write a big local array on the reused stack); three live contexts (handles `TH_HANDLE(n)` against the written-out `0xFF000001/2/3`, the fixed interleaving `A0B0A1B1A2B2`, the PCB word and the table base seen from inside each thread, the SR word `0x40000404` written the way `Thread_init_slots` does **before** the threads are opened (k = 1..4, the fourth into the reserved slot) and still there after the opens, the switches, a close and a reopen; gp and sp recorded);
the table limits and every loud failure (bad handle, closing the main thread, a fourth task); a thread closing itself (the game's own `Thread_exit` and a hand-written twin: `CloseTh` returns 1, the TCB free and the PCB word unchanged seen from inside, `ExitCriticalSection` working after the close, the switch to main or to a thread not yet started, the slot reopened with the same handle, `OpenTh` between close and switch loud, 340 + 320 cycles with the mapped address space bounded; both resource checks fail with `reap` not freeing); the event table (the memory card's 8 events and the exception event with their handles, nothing delivered → 0, deliver → 1 then 0, ready → disable → test is 0, ready → enable → test is 0, disabled and closed events not delivered, handle reuse, the callback mode never ready, a callback event with a NULL function staying busy, the full table);
resources across repeated abandonment (320 restarts of a thread suspended with a live address-taken local, and 40 coroutines parked then given back by `pc_coro_release_all`: the address space in `/proc/self/maps` must not grow by more than 4 MiB; under ASan with `detect_stack_use_after_return=1` the unfixed code grew it by 2.8 MiB per restart, and both checks fail with `san_retire` disabled);
critical-section balance (also across a switch); a 128 KiB local on the default stack; the guard page in a child process (the byte just below the stack kills the child with SIGSEGV, the lowest usable byte does not; an entry that returns aborts; each child has a 20 s deadline, a hanging one is killed and reaped, `EINTR` retried, and a control child that hangs proves the watchdog); a thread left suspended at exit (no leak under LeakSanitizer). `pc-threadtest: PASS (N checks; ...)`.
`pc_santest coro-overrun` (the twelfth negative control) overruns a local inside a coroutine and must be reported by ASan with the coroutine's own frame; the `none` control also runs a clean coroutine.

### What R4 still owes

`OpenTh` and `OpenEvent` take native function pointers. A thread entry or an event callback that asm-era code reads from a ps1ram word (`OpenEvent(0xF0000010, 0x1000, 0x1000, 0x8001246C)` is a literal address in asm today) is a `u32` and goes through `PS1_FN` at that call site, which needs the address-to-function table
(`pc_ps1_fn`, `docs/pc-data-model.md`, "Callbacks and resident targets"); the table now exists ("R4 table", generated by `tools/pc/closure.py`); there is one `/* R4 */` comment at each of the two places, to be resolved with `PS1_FN` when `pc_game` runs the threads. Also not done: the Redux probe of the kernel calls (`FlushCache` and the memory-card set-up calls are no-ops now: "libgte set-up and libsys").

## Memory card

Moved to [`docs/pc-card.md`](pc-card.md) (the whole section, unchanged, with its subsections: the survey, the tool, the
measured record, "Measured record, T1" and "T1 r2", "T2: image core", "T3: operation model and BIOS-call HLE", "T4: host
side", "T5: replay check", "What this settles of \"Kernel and events\""); T7-T8 (the card layer and the screens in C) are now in
[`docs/pc-card.md`](pc-card.md) and T9a on (the load and Continue paths) in [`docs/pc-card-t9.md`](pc-card-t9.md).
Cards that start each stage at one of its own spawn points (`pc_game --save-pos`, `tools/pc/stage_spawns.py`, `SSWEEP_SPAWN=auto tools/pc/ssweep.sh N`)
and the per-stage table of what Continue from them does: [`docs/pc-stagecards.md`](pc-stagecards.md).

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
`build/pc/libcd/main.log` (2026-10-03), `build/pc/kernel/kernel.{log,json}` (2026-10-04), `build/pc/libcard/*.log` of that day (**historical**; `redux_libcard.py`'s own `pcsx.json` names no BIOS, and **that** is the effect that was not checked here: measured 2026-10-06, task m7-card-t1, a run with no `-bios` is **OpenBIOS even with `Scph7001.bin` beside the binary**, so those five captures ran on OpenBIOS: the BIOS of the old libcard captures is **inferred** (their `InitPAD` cycle count equals an OpenBIOS run's, 167,611, against 39,324 on SCPH-7001), not recorded; the sixteen captures of `build/pc/libcard/` from 2026-10-06 on **record** theirs in `<variant>.bios`, `bios SCPH-7001 (US) (502224b6) [Scph7001.bin]`, the tool passing `-bios`; the exception to the survey's "every tool ran on the retail BIOS" is therefore `redux_libcard.py` before that date, and **only** it: the other tools' `pcsx.json` handling was not examined and `redux_rand.py` measured the opposite for a scratch directory without a `pcsx.json`), `build/pc/fncov/pass*.log`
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

**Stage path after.** `tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 0 --timeout 600 --trace-state` still ends at `pc_missing_func: st00:St00_spawn_effect_random_x` (140 bytes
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
| `InitCARD(pad_enable)`, `StartCARD`, `_bu_init` | the card HLE (T3) | moved to `src/pc/psyq/libcard.c` with the measured returns (0 then 1, 1, 0) and the events `_bu_init` leaves (`docs/pc-card.md`, "Memory card", "T3: operation model and HLE"); the one call site (`src/main/memcard_save.c`, boot) ignores the results [R], and on the boot rung with the fresh in-memory card of `pc_game` nothing waits for them |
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
| `MulMatrix2(m0, m1)` | real: `MulMatrix0(m0, m1, m1)` (the library's code is `MulMatrix`'s with the product stored over `m1`; returns `m1`, `m0` left alone; GTE state as `MulMatrix0`) | [M] 380 cases (both buffers looked at, `m0 == m1` included), all 64 registers (`pc-gtemat --only MulMatrix2 MulMatrix`, 2026-10-13: both `MATCH`) |
| `SquareRoot0(x)` | real: for `x >= 0`: the table-free integer root the original computes through `LZCR` (`n = LZCR`, `e = n & ~1`, `y = x << e`, the root of `(y >> 24) << 18` shifted by `3 - e/2`); for `x < 0` the same `i = (x << e) >> 24` and shift, the root being one halfword of `D_80092348` (entry `750 + i`, `i <= 191`; `x = -1` returns 0 without a read); **it leaves `LZCS = x` and `LZCR` changed** as the original does. Not exact (`SquareRoot0(1000000) = 999`) | [M] 659 cases for `x >= 0`; the negative input is handled, derived from 412 Redux observations of negative inputs (a Read watch over RAM during each call: one halfword read, at `0x80092924 + 2 * i`) and all 1,071 cases of the default plan (`make pc-gtemat`) match, as do 6,471 of a second seed; native test in `pc_libgtetest` |
| `ratan2(y, x)` | real: a 1,025-entry table **computed on first use** in `libgte.c` (no array of the library's results is kept in the repository: `docs/legal.md`; `floor(atan((i + 0.367) / 1024) * 2048 / pi + 0.505)`, a formula that reproduces every measured entry with the value nearest an integer 0.0005 away; the libm of another host could differ in principle, so the plan keeps the exhaustive comparison), index `floor(min * 1024 / max)` (from `min >= 2^21`, where `min << 10` stops fitting 32 bits: `min / (max >> 10)`, [M] 6,612 cases, 24 tell the rules apart) on the 32-bit absolute values (`INT_MIN` stays negative as in the original, measured on 16 combinations), then the octant and quadrant folds; no GTE register touched. **`max == 0`** (all [M], the game's library in PCSX-Redux (BIOS not recorded), not a console; the mechanism inside the library is not known): `(0, 0)` returns 0, seen passively in the game's own calls at the title scene (every frame while the camera stands still; no exception raised) and actively by the probe stub calling the EXE's library; `(0, INT_MIN)` and `(INT_MIN, 0)` did not return in the probe stub (the runs timed out), and the PC aborts with `ps1_fatal` | [M] the default plan's cases incl. **every** `(i, 1024)`, `i = 0..1024` (the whole table, so a host whose libm rounds differently fails `make pc-gtemat`; `tests/test_redux_gtemat.py` checks the plan reaches all 1,025 ratios) and the 2^18..2^25 range; `(0, 0)` is a plan case, the `INT_MIN` stop is tested natively (child process) |
| `catan(x)` | real: **a CORDIC loop over a table the library reads**: twelve 32-bit words at the data symbol `D_80092B64` (atan(2^-i) in 4096ths of a turn; ten are used), found by a Read breakpoint over main's data section while the probe stub called the function. **The HLE reads the words from `ps1ram` at run time**, as `rsin`/`rcos` read `D_80092348`; the repository holds no copy of them (`docs/legal.md`); `pc_game` has the EXE's data in place, the native tests write a synthetic table there. The loop was fitted to the results (the library's code was not read). The vector `(X, Y) = (4096, x)` is turned for ten steps `i = 0..9`: `Y >= 0` (zero included): `X += Y >> i`, `Y -= X >> i`, angle `+= table[i]`; else the other way round (`X -= Y >> i`, `Y += X >> i`, angle `-= table[i]`); wrapping 32-bit arithmetic, arithmetic shifts. The result is a sum of ten signed table entries (so within +-1133 with the library's table, the sum of its ten entries), a large `\|x\|` saturates and a huge one gives whatever the wrapped `X`/`Y` give; not odd-symmetric. **No GTE register is touched** | [M] 74,639 cases (`--count 300`): every 16-bit input `-0x8000..0x7FFF`, the 32-bit extremes and their neighbours, powers of two with a small factor, 9,000 random values of every bit length; return and all 64 registers equal Redux's (the real table is in the booted EXE). Native: hand-traced rows on a made-up table, properties on a formula table (`pc_libgtetest`) |
| `ccos(a)` | real: the library's second cosine, a coarse one (`rcos` is the exact table): within 122 of `4096 cos(a)`, `ccos(0) = 4095`, `ccos(2048) = -4095`. The angle is made non-negative (`\|a\|` in 32 bits, so `INT_MIN` stays at 2^31) and cut to 12 bits, `s`; quadrant `q = s >> 10`, `l = s & 1023`: `q = 0`: `C(l)`, 1: `-C(1023 - l)`, 2: `-C(l)`, 3: `C(1023 - l)`; `C(z)` is six CORDIC steps from `(X, Y) = (2487, 0)` (2487 = floor(4096 / the steps' gain), the gain being the product of `sqrt(1 + 2^(-2i))`, i = 0..5, 1.6468), over six words at the data symbol `D_80092B4C` that the HLE reads from `ps1ram` at run time like `catan`'s (none stored in the repository), each `z >= 0`: `X -= Y >> i`, `Y += X >> i`, `z -= table[i]`, else the other way round, then the leftover angle as a small rotation, `X - ((Y * z) >> 12)`. A negative angle is the mirror of the positive one, not the shifted one (`ccos(-a) = ccos(a)`, but `ccos(a - 4096) != ccos(a)` for most `a`). **No GTE register is touched** | [M] 15,302 cases: the angles `-4096..8191`, the 32-bit extremes, 3,000 random angles of every bit length; return and all 64 registers equal Redux's. Native: hand-traced rows on a made-up table, properties on a formula table |
| `OuterProduct0(v0, v1, v2)` | real: RT saved (control 0..4), RT = diag(v0) as the library lays it out (control 0, 2, 4 = the low halfwords of `v0`), IR1..IR3 = `v1`, `gte_op(0)`, `v2` = MAC1..3 as words (its fourth word is not written), RT restored; FLAG, IR, MAC are the command's | [M] 3,090 cases, all 64 registers |
| `SetRotMatrix(m)`, `SetTransMatrix(m)` | real: RT (control 0..4) = `m`'s nine halfwords in the packing above (`SetRotMatrix`); TR (control 5..7) = `m`'s translation words (`SetTransMatrix`); **nothing else is touched** (not the other matrix half, no data register, no FLAG) | [M] 310 cases each (edge matrices, translations at the 32-bit extremes, random with a random pad), all 64 registers |
| `RotTrans(v0, v1, flag)` | real: `VXY0`/`VZ0` = `v0`, one `MVMVA(sf=1, RT, V0, TR, lm=0)` on the registers as they stand (RT and TR are the ones `SetRotMatrix`/`SetTransMatrix` loaded; they are not touched), `v1` = `MAC1..3` as words (no saturation: the fourth word is not written), `*flag` = the FLAG register word, **the same word is returned**. Leaves VXY0/VZ0, IR, MAC and FLAG as the command does | [M] 479 cases, all 64 registers (zero and identity matrices, translations to INT_MIN/INT_MAX, 16-bit extremes of the vector: 42 distinct FLAG words, incl. IR1..3 saturation and the error bit); the return and `*flag` equal the FLAG register in every case |
| `OuterProduct12(v0, v1, v2)` | real: `OuterProduct0`'s sequence with `gte_op(1)`: RT saved and restored, RT = diag of `v0`'s low halfwords, IR1..3 = `v1`, `v2` = MAC1..3 (the cross product `>> 12`, floor) as words, the fourth word not written; FLAG, IR, MAC are the command's | [M] 856 cases, all 64 registers (products around 2^12 and 2^15, 16-bit and 32-bit extremes) |
| `NormalColorCol(v0, v1, v2)` | real: VXY0/VZ0 = `v0`, RGBC = `v1`'s word, `gte_nccs()`, `v2` = the new RGB2 word | [M] 3,040 cases, all 64 registers |
| `VectorNormal(v0, v1)` / `VectorNormalS(v0, v1)` | real, [M]: IR1..3 = the low halfwords of `v0`'s components, SQR, S = MAC1+MAC2+MAC3 (32-bit signed), LZCS = S, `n` = LZCR, `IR0 = vnorm_table[((S << (n & ~1)) >> 24) - 64]` (192 entries computed on first use as `isqrt(2^30 / idx)`, integer arithmetic, equal to `floor(32768 / sqrt(idx))` for every index; the plan reaches every index 64..255, checked by `tests/test_redux_gtemat.py`; nothing of the library's results is stored), IR1..3 reloaded, GPF, result = MAC >> ((31 - n) >> 1); words (`VectorNormal`, returns S, fourth word untouched) or halfwords (`VectorNormalS`, void). Registers left changed: IR0..3, RGB0..2, MAC1..3, IRGB, ORGB, LZCS, LZCR, FLAG. **A zero sum (hang) or a sum of 2^31 and more (overflow trap) is never planned; the PC stops with `ps1_fatal`** [A] (tested natively in a child process: zero, wrapped-to-zero and `32767 x 3`) | [M] 4,712 / 4,708 cases, every table index 64..255, every `n`, components beyond 16 bits |


**libgte functions still without an HLE** (survey of the `jal` sites in `main.elf` and the 44 overlay ELFs, 2026-10-04; callers by overlay): `MulMatrix2` (shl_09, st06, st1a) was the only one left (none entered up to the stage rung's coverage run); it has an HLE since `m7-headers4`. `catan` and `ccos` (`psyq_catan`/`psyq_ccos`, game code in main only: `func_8001E83C`, `Stage_main_step`'s `Bearing_between_svec`, `Stack_switch_high`'s heading and `ccos` sites) have an HLE since `m7-catan`. `SetRotMatrix`, `SetTransMatrix`, `RotTrans` (the play path's `Actor_probe_player_direction`, 9 of the 21 presses stopped on the first) and `OuterProduct12` (behind the still-asm `Math_steer_direction`) have an HLE since `m7-gtemat2`. `ApplyMatrixSV` (st00 6, st02 6, st16 4, st1a 5, 6 more overlays), `RotMatrixX` (st00 2 and 8 more overlays), `RotMatrixZ` (12 overlays, not st00) and `MulMatrix` (12 overlays and main) were the ones the stage path reaches or sits next to; they have an HLE now.

**The matrix calls and the GTE.** `make pc-gtemat` (below) compares, for every case, the return value, **all 64 GTE registers after the call** and the buffers the case looks at, with the original library in PCSX-Redux. Registers a call leaves changed are part of the contract ("[M] all 64 registers"): a later game command may rely on a loaded RT. The PC GTE and Redux's differ in the acknowledged classes of `config/pc_gte_acknowledged.yaml`; none of them showed in these 19 functions' 66,605 cases (`--count 3000 --seed 23`; the four play-path calls were measured with the default `--count 300 --seed 1`: 1,955 cases, all `MATCH`; `catan` and `ccos`, also with the default: 89,941 cases, all `MATCH`: the first one's plan is every 16-bit input).

**`make pc-gtemat`** (`tools/pc/gtemat_check.py`; needs `make`, `make extract` and `make redux`; not part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`): `tools/pc/redux_gtemat.py` boots the built `ROCK_NEO.EXE` in Redux, its crt0 runs, and a stub of ours (`tools/pc/redux/gtemat_stub.S`) calls one library function per step with our arguments and a GTE register image (`redux/gtemat_probe.lua` logs the 64 registers before and after, `v0`, and the buffers). `pc_libgtetest --replay IN OUT EXE` plays the same plan through the HLEs (the library's own sine table from the extracted EXE, SHA-1 checked), the wrapper compares per function: `MATCH <fn>: N cases` or `DIFF <fn>: first at <case tag>: ...`, then a negative control (a changed register word must be reported). `--reuse-redux` re-judges a change of `src/pc/` against the kept recording (its identity: the Redux binary, probe, stub, the booted `build/us/ROCK_NEO.EXE`, whose SHA-1 must be the original's or the run is exit 2, the addresses resolved from `build/us/main.elf` and the plan; a change of the HLEs is not part of it). Output only under `build/pc/gtemat/`. Last line `pc-gtemat: PASS (...)` / `FAIL (...)`.

**`rsin` / `rcos`.** The library's table is a quarter wave in main's data: 1,025 `s16` at the data symbol `D_80092348` (the generated `syms.ld` places it in `ps1ram` at the PS1 offset; splat's name, no C object owns it yet, so the name moves with the data's conversion). Entry `i` is `round(4096 sin(2 pi i / 4096))` for `i = 0..1024`, so `[1024] = 4096`. The rule: `x = a & 0xFFF` (the angle as an unsigned 32-bit value, 4,096 steps per turn, so a negative or oversized angle wraps); `x <= 1024` reads `t[x]`, `x <= 2048` reads `t[2048 - x]`, `x <= 3072` reads `-t[x - 2048]`, else `-t[4096 - x]`; `rcos(a) = rsin(a + 1024)`, the addition wrapping unsigned. **Derived from observation, not transcribed:** the original `rsin`/`rcos` were run in a throwaway interpreter (scratch only, nothing kept) on every angle in -9000..8999, the 32-bit extremes and 20,000 random 32-bit angles, and each result compared with this rule applied to the table's bytes: no difference. The table equals round-to-nearest `4096 sin` at all 1,025 entries (checked in the scratch run), so a `sin()` formula would agree today, but the lookup reads the table: no dependence on the host libm's rounding, and the data stays the one thing the lookup and the game share. The return type is `s32` (the game passes 0..8191 and uses the 4.12 result).

**Tests.**
- `pc_libgtetest` (`src/pc/libgtetest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a` and `syms.ld`, no game data): the set-up calls from a state where the seven registers hold garbage and the others distinct values, every control register read back through `pc_gte_cfc2` (the seven written ones equal the table above, the other 25 unchanged; a second `InitGeom` changes nothing more; `SetGeomOffset` with the game's values, signs and the extremes; `SetGeomScreen`); the no-ops assigned to pointers of the declared types and the GTE untouched; `rsin`/`rcos` on a table **built in the test and written through the library's own symbol** (round-to-nearest of the sine, then a pseudo-random table that is no sine at all, so the lookup must read the table): every input -20000..20000, the 32-bit edges and 20,000 random angles against a reference built differently (a full 4,096-entry sine mirrored out of the same quarter table), and by-hand spot values. Four mutations of `libgte.c` (a quarter turn off by one, a missing negation, a shift by 15, a wrong `H`) each fail it.
- `make pc-gtelib` (`tools/pc/gtelib_check.py`; needs `make extract` and `make`; not part of `make`, `make check` or `make pc-test`; part of `tools/ci_local.sh --pc` and `make pc-san-test`): `pc_libgtetest --real EXE OUT` loads ROCK_NEO.EXE's text into `ps1ram` (so the library's own table is in place) and writes `(angle, rsin, rcos)` for 36,876 angles: -16384..16383 (eight turns, negative included; the game passes 0..8191), 12 edges, 4,096 pseudo-random 32-bit angles. The wrapper reads the table's address from `build/us/main.elf` and its 1,025 halfwords from `extract/us/disc/ROCK_NEO.EXE` at run time (the EXE's SHA-1 per `config/disc.us.yaml`), builds the reference, and compares; three mutated references (an entry off by one, the third quadrant not negated, the cosine one step short of a quarter turn) must each differ, or the comparison proves nothing. The result file is under `build/pc/gtelib/` (derived values, gitignored); the log and the output name angles and counts, never table values; the output-path rules are `pc-cd`'s (`cd_check.under_build`, a no-follow log, a result file removed first if it is a plain single-link file, else a setup error). Tests of the wrapper and, on a synthetic EXE built from the formula, of the C side: `tests/test_gtelib_check.py`.

**What retires the assumptions.** DQB, ZSF3 and ZSF4: the cold-start probe (study task 3, C.5 item 2) ran the original `InitGeom` after garbage was written to the registers: all three overwritten (`d6aefd2`), now [M]. `__main`: study task 3 (`redux_kernel.py`, the kernel-call probe) also counts the functions entered and the RAM stores made between `__main`'s entry and its return in Redux (facts only); retired by `d6aefd2`: no function entered, no store, so the PC needs no constructor list (had either shown one, it would). (The M7 task list lives in `.team/m7-design-r1-report.md`, not in the repo, so the item is recorded here.) `FlushCache`: nothing to measure (it has no effect on the PC); it only matters if the PC ever runs code it loaded. The card calls: the `libcard` HLE and its Redux probe (study B.3, task 19).

## libsnd/libspu stubs

M7 task `m7-sound` (study `.team/m7-design-r1-report.md` C.4, C.5 items 1 and 4, Decision 3; the user chose option (a): API-boundary stubs, no audio). `src/pc/psyq/libsnd.c` and `src/pc/psyq/libspu.c` (two files: the headers and the library's own split are the same; one holds the bank state, the other four SPU calls) are in `libpcrt.a`; the shared record is `src/pc/runtime/snd.h` (private to the runtime and its tests: per call a count and the scalar arguments of the latest call, `pc_snd_reset`, the reserved-voice count and the bank table's state for the tests). Prototypes: `include/psyq/libsnd.h` (existing; **two hunks added**: `s32 SsUtGetVagAddr(s16 vab, s16 vag)` and `void func_80070974(s32 arg0)`, with the types `src/main/cd_loader.c` declares locally, and `SsVabTransCompleted` now returns `s16`: the original's `v0` was 1 and the game ignores it, so no PS1 codegen changes: `make check` is the proof) and the new `include/psyq/libspu.h` (`SpuSetKey`, `SpuGetKeyStatus`, `SpuSetKeyOnWithAttr`, written from the game's use; no game TU includes it, the game declares `SpuSetKeyOnWithAttr` locally). All 24 calls the boot, title and stage rungs make without an HLE are covered: the boot rung's calls without an HLE went from 17 to 0 (title and menu 37 to 15, stage 42 to 18; the 15 left are the libgte matrix calls, a later task). D9 S9 now copies VAB bodies into software SPU RAM and returns their sample addresses; S10 sequences the scores; S8 (`libspu1`) drives the software SPU from `libspu.c` and the volume calls through `src/pc/spu/spu.h` only (voice attributes, keys, the key status, the main and CD volumes; the reverb settings stored for S14). Bank state is native and holds no pointer (C8).

**The probe.** `tools/pc/redux_libsnd.py` + `redux/libsnd_probe.lua` (`docs/emulator.md`, "libsnd probe") run the original library in PCSX-Redux under the boot smoke (title, New Game menu, first stage, 450 live frames): every call to the 24 functions with `a0..a3`, the caller (game or library code), `v0`; at each `SsVabOpenHeadSticky` the header's size and count fields as numbers (never bytes), the bytes the call changed in the head in place (offset ranges), and every later load from the head by game code or library code (offsets, widths, counts). One run: 5,576 calls, 7 bank opens, no probe error. **Game-code calls per smoke state** (the library's own 2,598 `SpuSetKey` calls are left out; the PC build has no library code):

| state | calls by the game |
|---|---|
| boot (the logo state, up to the title overlay) | `SsInit`, `SsSetTableSize`, `SsSetTickMode`, `SsSetSerialAttr`, `SpuSetEnv`, `SsStart`, `SsSetReservedVoice`, `SsUtSetReverbType`, `SsUtReverbOn`, `func_80070974` once each; `SsSetSerialVol` 142, `SsSetMVol` 141, `SsSetStereo` 141; `SsVabOpenHeadSticky` 2, `SsVabTransBodyPartly` 236, `SsVabTransCompleted` 236 |
| title | none |
| menu | `SsSetSerialVol` 155, `SsSetMVol` 256, `SsSetStereo` 256; `SsVabOpenHeadSticky` 2, `SsVabTransBodyPartly` 236, `SsVabTransCompleted` 236, `SsVabClose` 2; `SsUtKeyOffV` 2, `SpuGetKeyStatus` 2, `SpuSetKeyOnWithAttr` 2, `SsUtGetVagAddr` 2 |
| stage (the load) | `SsSetMVol` 26, `SsSetStereo` 26, `SsUtSetReverbType` 1, `SsUtReverbOn` 1, `SpuGetKeyStatus` 2, `SpuSetKeyOnWithAttr` 2, `SsUtGetVagAddr` 2 |
| live (450 frames) | `SsSetSerialVol` 89, `SsSetMVol` 219, `SsSetStereo` 219; `SsVabOpenHeadSticky` 3, `SsVabTransBodyPartly` 162, `SsVabTransCompleted` 162, `SsVabClose` 1; `SsUtKeyOffV` 2, `SsSetRVol` 1, `SsUtSetReverbDepth` 1 |

Two corrections to the study: `SsSetReservedVoice` is called **once** (`0xF`, returns 15) and the game ignores the result (a statement in `Sound_mixer_step`; the study had it compared, and "later calls return 1" was not reproduced); and the 900 `SpuSetKey` calls per 450 live frames are the library's own (it calls the SPU library itself), not the game's `Sound_key_off_voices_15_to_23`, which made no call in these phases.

**Contract table.** Source: [M] recorded in Redux by the probe, [R] the game's own call site, [P] the public VAB layout, [A] an assumption. A call is recorded (count and scalar arguments) and answered; `tools/pc/libsnd_check.py` (`make pc-libsnd`) replays the recorded calls through the stubs and compares each return with Redux's.

| call | current behavior | source | assumption and what retires it |
|---|---|---|---|
| `SsInit`, `SsSetTableSize`, `SsSetTickMode`, `SsSetSerialAttr`, `SpuSetEnv`, `SsStart`, `SsSetStereo`, `SsUtSetReverbDepth` | void, record, nothing happens (`SpuSetEnv`: [R] its record's one field is no register the software SPU has) | [R] statements in `Sound_init`, `Sound_mixer_step`; [M] the original's `v0` after them was a leftover register (60, 5, a stack address, 0, 1), not a result | none: no result exists; retired by the SPU model (D9, real sound) only as far as the effect |
| `SsSetMVol(l, r)` | the SPU's main volume, direct mode: `(level * 81h) & 7FFFh` per side (= `level * 3FFFh / 7Fh`, no clamp; 40h -> register 2040h, level 16512 after the register's x2) | [R] `Sound_mixer_step`; [P] psx-spx Main Volume (bit 15 clear = direct, level = register x 2); [M] S19, R2 `r2_vol` (0..7Fh, 80h -> 4080h, FFh -> 7Fh, -1 -> 7F7Fh) | none ([A] before S19: `(level * 7FFFh / 7Fh) >> 1`, clamped) |
| `SsSetSerialVol(s, l, r)` | `s` 0: the SPU's CD input volume `min(level, 7Fh) * 102h` (= `* 7FFEh / 7Fh`: 7Fh -> 7FFEh; none below 0: -1 -> FEFEh), through `pc_spu_cd_input` with no frames (the audio sink reads it back with `pc_spu_cd_volume`); other `s` recorded only | [R] `Sound_init` `(0, 0x7F, 0x7F)`, the game's fades; [P] psx-spx CD Audio Input Volume (signed 16-bit); [M] S19, R2 `r2_vol`; [M] `s` 1 writes the external input volume with the same law (40h/7Fh -> 4080h/7FFEh) | serial 1 (external) has nothing on it, so native records it only |
| `SsUtSetReverbType`, `SsUtReverbOn`, `SsSetRVol` | the SPU's reverb settings (`pc_spu_reverb_set`: type, the master enable, the output volume `level * 7FFFh / 7Fh` in 16 bits, no clamp (80h -> 8101h, 7FFFh -> 0, -1 -> FEFEh); since S14 a voice's EON bit comes from the keyed tone's mode byte, `docs/sound-d9-reverb.md`) | [R] `Sound_mixer_step`, the stage start; [P] psx-spx EVOLL/EVOLR; [M] the scale, S19 R2 `r2_vol` | [A] `SsUtReverbOn` marks every voice (EON); S14. `SsUtSetReverbDepth` writes the same pair with the same scale [M] (R1, R2): S20's (`docs/sound-d9-reverb.md`, "S19 and S20") |
| `func_80070974(0)` | void, record, no effect | [R] statement in `Sound_mixer_step` before `SsSetReservedVoice`; name kept (the library's own reset of the voice table, named by its address) | [A] nothing in game code reads the tables it writes ([R] no reference to them); the SPU model |
| `SpuSetKey(on_off, mask)` | 1 keys the voices on, 0 off, written at once (`pc_snd_spu_write_keys`), the key shadow follows; other `on_off` ignored; libsnd's queued `SsUtKeyOnV`/`SsUtKeyOffV` requests stay queued | [R] one caller, `Sound_key_off_voices_15_to_23` (asm): `(0, 0xFF8000)`; [M] no game call in the recorded runs (the library's own 2,598 calls); [P] psx-spx KON/KOFF; [M] S19, R2 `r2_ks` (`SpuSetKey(2, m)`: no key write, the status unchanged) and `r2_pair` (a queued on or off of the voice is still written at the next tick) | none |
| `SsSetReservedVoice(n)` | records `n`, returns `n` | [M] `(15)` returned 15, the only call; [R] ignored | [A] any other argument: the original probably refuses a count above the 24 voices (`-1`); no game call passes more than 15. A probe with other arguments |
| `SsUtSetReverbType(t)` | returns `t` | [M] `(0)` returned 0 at boot, `(2)` returned 2 at the first stage; [R] ignored | [A] an unknown type probably returns `-1` |
| `SsUtKeyOffV(v)` | returns 0; queues voice `v`'s key off, written at the start of the next `pc_snd_seq_tick`, where the key shadow follows; ends a sequence's ownership of the voice (its release tail then frees it for the allocator), and cancels a key on of `v` queued in the same tick (S11) | [M] 0 on all 4 calls; [M] the SPU write ~0.016 s later (`docs/sound-d9-study.md`); [M] S19, R2 `r2_ks`: the status stays 1 in the frame of the call, 2 after the write; `r2_pair`: an on then an off in one frame write no key on; [R] `Sound_key_off_voice` returns nothing | [A] `v` outside 0..23 does nothing |
| `SsUtKeyOnV(v, vab, prog, tone, note, fine, voll, volr)` | stores voice `v`'s registers from the bank's tone (sample address, ADSR, pitch by rule P, a linear gain `16383 * vol/127 * tone/127 * program/127 * bank/127`) and queues them and the key on to the next `pc_snd_seq_tick` (cancelling a queued `SsUtKeyOffV` of `v`; a second call in the frame replaces the registers); the voice leaves any sequence, and the allocator passes over it while a free voice is left and may take it after that (rule A); returns `v`, or -1 for a voice outside 0..23 or an unknown bank, program, tone or sample | [R] no game caller (Psy-Q API completeness, D9 S11); [P] psx-spx voice registers; [M] S19, R2 `r2_ks`/`r2_pair` (the registers and the key at the tick; the gain 1625 and 7313 at tone 16/72, bank 100; the pitch) and `r2_hold` (no hold: the 15th note of a tick took the voice) | [A] the -1 cases; the call's `fine` added to the tone's |
| `SsVabOpenHeadSticky(addr, id, sb_addr)` | returns `id`, retains the SPU byte base and a copy of all 256 lengths; no head pointer retained or head rewrite | [M/P] D9 study, bank layout; [M] accepted opens return their ID | [A] `-1` for malformed/inconsistent heads, invalid IDs, or body span rounded up to 64 bytes outside 512 KiB; failed opens preserve the old slot; a valid reopen replaces it and resets progress. Head outside `ps1ram` aborts as before. Failure/reopen probes would retire these choices |
| `SsVabTransBodyPartly(buf, size, id)` | synchronous copy to base + logical offset; final span rounded up to 64 bytes from the supplied buffer; `-2` while incomplete, then `id` | [M] 634 calls, 627 incomplete returns; D9 study's 1,120-byte final logical part wrote 1,152 bytes | [A] other sizes copy their logical span, rounding only the final part; a final caller size smaller than that rounded span returns `-1` and leaves the bank incomplete until a sufficiently padded buffer is supplied. Non-64-byte intermediate parts can also leave insufficient SPU tail room. Open reserves the total body span rounded to 64 bytes, so 64-byte-aligned parts with sufficient final source padding can finish; empty body completes once. Invalid ID/size, completed bank, insufficient source span or SPU room return `-1` without changing RAM/progress. Other-size/failure probes would retire these choices |
| `SsVabTransCompleted(m)` | returns 1 | [M] 1 on all 634 calls; [R] ignored; native copies finish before returning | none |
| `SsVabClose(id)` | releases bank state and leaves SPU RAM intact | [M] three closes preserved their RAM spans; [R] void | [A] closing an unknown or closed bank is ignored |
| `SpuSetKeyOnWithAttr(&attr)` | records the voice and field masks; for each voice of the mask writes the fields the mask names as raw registers (`pc_spu_voice_set`: volumes, pitch, start address, ADSR1/2), then keys the voices on together; the shadow follows | [R] `Sound_voice_start` fills the record, mask 0x60093; [M] the first word is the voice mask; [P] psx-spx voice registers | [A] the bit of each field (`include/psyq/libspu.h`), one volume or ADSR word alone keeps the other's last value, a refused address still keys on, a queued `SsUtKeyOffV` of the voice is dropped (R2 `r2_pair` measured `SpuSetKey(1)` instead, which leaves the queued off: evidence against this; no fixture called this one) |
| `SpuGetKeyStatus(mask)` | the mask's lowest voice, from its written key (the shadow) and its ENVX: 1 keyed on with ENVX above 0, 3 keyed on with ENVX 0, 2 keyed off with ENVX above 0, 0 keyed off with ENVX 0; empty mask -1 | [M] S19, R2 `r2_ks` (17 reads beside the voice's ENVX: 3 at the frame of a key on, 1 after, 2 through the release, 0 at its end; masks 3h -> 3, 6h -> 2, 5h -> 3, 0 -> -1); the plain smoke: 0 three times, 1 once; the scripted recording (below): 1 on 83 of 88 calls, 0 on 4, 3 on 1 (its "ENVX 0 at all 88" came from a register file without the live envelope); [R] `func_8001A834` compares with 1 | [A] bits past voice 23 (an empty mask: -1) |
| `SsUtGetVagAddr(vab, vag)` | `base + 8 * sum(lengths[0 .. vag-1])`; argument is the VAG number from tone +0x16 | [M] all 92 results in the D9 study follow this formula; [R] the caller passes it to `SpuSetKeyOnWithAttr` | [A] invalid bank, zero/negative VAG or VAG above the declared count returns `-1`, outside valid SPU byte addresses; failure values remain unmeasured. The old zero-return acknowledgement is removed |

**The VAB layout and the transfer count** (public format [P], every number confirmed by the 7 opens; sizes and counts only). The head: a 32-byte header (form word `pBAV` at 0, file size at 0x0C, programs `ps` at 0x12, tones at 0x14, VAGs at 0x16), 128 program records of 16 bytes (to 0x820), 16 tone records of 32 bytes for each program (`0x200 * ps`), then 256 halfwords, the size of each VAG in units of 8 bytes; the head ends after that table: `hsize = 0xA20 + 0x200 * ps`. The body (the VAGs) is `file size - hsize`, and on all 7 banks it equals 8 times the sum of the table. The recorded banks (ps 3 to 7, 10 to 35 VAGs, bodies of 59,296 to 337,104 bytes) took 71 (id 0), 165 (id 3), 36 (id 2), 29 (id 3 again) and 97 (id 4) calls (banks 0 and 3 are opened twice, at boot and in the menu: 7 opens in all), each ceil(body / 0x800): 234 `-2` returns plus the final `id` in the 236 calls of the boot's or the menu's two loads. The HLE copies the table when opened (entry zero is zero, declared samples are 1..`vs`), sums its lengths, and counts logical bytes down per transfer. [A] nonzero entries outside that range and a sum inconsistent with the stated file size are rejected. Each header read fits both its stated size and `ps1ram`; the logical body must fit at the requested SPU byte base. The game copies the next 0x800 bytes into its staging buffer between the calls, so an immediate `id` would change what the RAM comparison sees; this does not.

**S9 bank storage.** SPU RAM is a separate 512 KiB address space, never a host pointer or a `ps1ram` offset. The copied table survives overlapping VH staging slots. Transfers consume the supplied ring bytes before returning, including final DMA padding; later ring reuse cannot alter SPU RAM. The 72,800-byte bank takes 36 parts: the final 1,120 logical bytes copy 1,152 supplied bytes. Close changes only bank state. [A] no allocator or overlap rejection is added: caller bases determine placement, and overlapping successful transfers overwrite their destination bytes.

The public layout source is [psx-spx VAB/VH/VB](https://psx-spx.consoledev.net/cdromfileformats/#cdrom-file-audio-sample-sets-vab-and-vhvb-sony); the separate address space is [psx-spx SPU](https://psx-spx.consoledev.net/soundprocessingunitspu/). The game's stored `ps` layout, 64-byte final span and address formula are measured facts in `docs/sound-d9-study.md`, not inferred library code. S10 can build sequencing on these bank IDs and sample lengths; S11 can use the SPU byte addresses and already copied ADPCM data when programming voices. Tone parsing, voice allocation, SEQ/SEP playback and libspu attributes are still separate work.

**Decision 3, the head rewrite.** The original `SsVabOpenHeadSticky` rewrites the head in place: 534 to 584 bytes per bank, all between offsets 0x28 and 0x81B (in the 128 program records, up to bytes 8 to 15 of each 16-byte record). The probe's head-read measurement (a Read breakpoint on the head from the open to the `SsVabClose`, each load classified by the pc: library text or game): **the game's own loads of a head are 7 per sound start, 1 to 4 bytes wide, all inside one tone record** (the tone records start at 0x820 and are 32 bytes each; the loads are at bytes 2 to 0x17 of the record: 0x862-0x877, 0xCE2-0xCF7 and 0xC22-0xC37 for the records the menu and the first stage's load start) in the menu and the stage's load, and **none at all in the live frames**; the title has none. The rewritten range is below every one of them. The library's own loads (offsets 0 to 7 and the program records) are not run on the PC. **Recommendation: (a) is enough for the title, the menu and the first stage; (b) is not needed.** Two consequences for the RAM comparison (`make pc-ramhash`): the heads sit at `VAB_AREA + id * 0x1820` (0x8014B000 to 0x801528A0, five slots), and after an open the 534-584 bytes of each head differ between the PC and Redux; those pages need an exclusion (H.2 class `sound-staging` in `config/pc_ram_excluded.yaml`) unless (b) is built; I did not add one (not in the task, and the PC does not reach the opens yet). (b) becomes necessary only if a later game path reads program records (function `Sound_voice_start` reads tone records through a pointer, [R]; the SUPPORT overlay and other stages are not measured).

**`SpuGetKeyStatus`, the key shadow (built in D9 S8, `libspu1`).** The one nonzero return (1) of the plain smoke came in the first stage's load, for a voice the menu keyed on and nothing keyed off (`SpuSetKeyOnWithAttr`'s voice mask 0x20000 two phases earlier). The game only lets a lower-priority command lose when the voice is keyed on. `libspu.c` keeps a 24-bit shadow, set by `SpuSetKeyOnWithAttr`'s voice mask and `SpuSetKey(1, mask)`, cleared by `SpuSetKey(0, mask)` and `SsUtKeyOffV`; it reproduces all four plain values, and `pc_sndtest` checks it directly. The replay cannot feed it: the recordings hold the record's address, not its fields, and the library's own key writes are not replayed, so every replayed status is 0 (acknowledged below; the real-sound replay, S12, would let it reproduce the 1s). The contract check lists the `SpuGetKeyStatus` differences in `config/pc_libsnd_acknowledged.yaml` with their reasons; a count that changes is a failure. Sample addresses now require exact comparison.

**The sequence player (task m7-sndsep).** The plain smoke never reaches it. `redux_libsnd.py --press cd:9+400 START --press cd:9+700 CROSS --until-pass 7700`
(scripted input through the chained `redux/frame_probe.lua`; the run fails unless the frame log shows every press at its moment, released, and the endpoint at
that pass) writes `build/pc/libsnd/libsnd-sep.json`, which `make pc-libsnd` replays beside the plain recording (34 watched functions). [M] In the live first
stage: `SsSetTableSize(_, 4, 4)`; one `SsSepOpen(0x8013B000, 4, 2)` returned 0; one `SsSepPlay(0, 0, 1, 1)`; `SsIsEos(0, 0)` returned 1 299 times (once a
frame); `func_80070694(0, 0, 0x64, 0x64)` 299 times (`v0` ignored). The user path (START three times) gives the same calls with `SsIsEos` 4,516 times;
neither run closes or stops a sequence. The game keeps the access number in its slot (-1 = none) and stores `SsIsEos`'s result each frame in the slot's
"played" byte, which `Sound_command_start_sep` reads to tell a repeated command from a new one. m7-mainbig4 converts `Sound_command_start_sequence`, the SEQ command twin, to FUNCTIONAL and adds native `SsSeqOpen`/`SsSeqPlay`. [R] Its open return is a slot halfword; -1 skips play, fade reset and command-id update. The caller passes play mode 1 and repeats 0 for a nonzero whole command byte 1, otherwise 1. The S10 native sequencer now parses the scores and advances them through `pc_snd_seq_tick()`; the caller fixture supplies synthetic empty scores so it continues to test the caller independently of score timing.

**D9 S10 sequencing.** `src/pc/psyq/libsnd_seq.c` reads the public SEQ/SEP formats with checked byte/VLQ readers, validates the complete linear event stream before allocating an access, and checks live RAM again while playing. SEQ ends at EOT within PS1 RAM; SEP records have their own checked lengths and sequential ids. The native sized entry additionally bounds both formats by the supplied length. It handles channel and meta running status, velocity-zero note-off, program changes, CC7/10 (and expression CC11), pitch bend, FF51 tempo changes, FF2F EOT and CC99/CC6 phrase loops. Other length-delimited meta and channel-pressure events are consumed without an effect; unsupported system events fail closed. [P] Sources: [psx-spx SEQ/SEP and VAB layouts](https://psx-spx.consoledev.net/cdromfileformats/), [loveemu's original SEQ format notes](https://loveemu.hatenablog.com/entry/20060630/PSX_SEQ_Format), and [psx-spx SPU pitch](https://psx-spx.consoledev.net/soundprocessingunitspu/). No library assembly or third-party implementation was read.

The S9 bank open copies public program/tone metadata before the game's staging head can be reused. Notes select every tone whose key range contains the key, resolve its one-based VAG through `SsUtGetVagAddr`, and program the SPU sample address, ADSR, pitch and stereo gain before key-on. Active controllers and bend update registers without rekeying. Note-off, stop, pause, close and EOT key off owned voices. These are voice events, not a claim of rendered-audio agreement (ADSR/mixing and S12 acceptance are separate tasks).

| call | current HLE | evidence and remaining measurement |
|---|---|---|
| `SsSeqOpen(addr, vab)`, `SsSepOpen(addr, vab, n)` | validate header, resolution, nonzero tempo, meter and stream; return lowest free access below s_max, or -1 without allocation; bank must be 0..15; SEP count must be 1..t_max | [M] first SEP access 0; [P] formats; [A] allocator, invalid-input policy and opening before the bank is resident; S2 will measure |
| `SsSeqPlay`, `SsSepPlay` | mode 1 starts a sequence; pause/resume is **unresolved** (S2's `b_pause` mode-0 call at t=8 did not stop the key-ons: `docs/sound-d9-study.md`), so no mode-0 or resume mapping is modelled; others ignored; repeats 1/2 mean one/two total plays, 0 infinite, negative treated as 1 | [M] recorded SEP `(0,0,1,1)`; [A] repeat/control details; S2 will measure |
| `SsSepClose`, `SsSeqClose` | key off the access's voices and free the shared access number; unknown ignored | [R] callers; [A] shared table/close details; S2 will measure |
| `func_80070114(acc)`, `_SsSndPlay_8007013c(acc, seq)` | stop all / one sequence and key off its voices; the next play restarts from the beginning | [R] callers; [A] stop semantics; S2 will measure |
| `SsIsEos(acc, seq)` | 1 only while playing; 0 before play, while paused, after stop, EOT or close, and for invalid ids | [M] 1 during recorded playback; [A] transitions; S2 will measure |
| `func_80070634`, `func_80070694` | clamp sequence left/right gains to 0..127 and update active voices | [M] recorded SEP gain arguments; [A] gain law and clamping; S2 will measure |
| `SsSetMono` | records the call only | [R] caller; [M] S19, R2 `r2_mono`: no SPU register store and no change to any voice volume, new notes pan as in stereo, a held note untouched | none |

**Integration and assumptions.** S6 calls `pc_snd_seq_tick()` once per nominal 60 Hz sound tick, after the game's vsync callback; this module has no SDL/wall-clock dependency and does not edit the clock. The accumulator uses integer resolution-microseconds and carries unused tick time through tempo changes. [A] events at zero delta begin on the first hook; **the recording wins over the old reading of the log** (D9 S18, recording R1, `docs/sound-d9-alloc.md`, "Rule T"): the one-hook lag of every recorded key on is not a later first event but the library's key write. Redux's tick `SsSeqCalledTbyT` writes the key masks (and EON) its previous tick collected before it walks the scores [M], so native now does the same (`seq_key_flush`): a tick's note keys reach the SPU at the next tick's start. The scripted capture: 81 of 81 score key ons on the recorded voice, 79 on Redux's tick, 2 (the stage score's first note, 25.000 nominal hooks after the play) one tick early [?]; its 161 ticks with differing masks fall to 38, listed in `config/pc_libsnd_acknowledged.yaml` (`bank: libsnd-sep: tick`, exact count and digest, so any other change fails `make pc-libsnd`); the game-over replay pairs 1,271 of its 1,273 key ons on Redux's tick. The first-hook [A] itself stays: R1 keys the jingle's first note (8.57 hooks) on at the 10th tick after `SsSepPlay`, consistent with it; a first event at delta 0 is not isolated by these figures); each track restarts its channels and tempo on a whole-score repeat; pause preserves its cursor/time but keys off held notes, which are not retriggered on resume. CC99 20/30 and CC6 implement one phrase loop, with count N meaning N extra traversals and 127 infinite; nested loops are unsupported. An event budget yields malformed zero-time infinite loops to the next hook. S2 will measure repeat 0/1/2, pause/stop/close, first-event phase, phrase counts and suppression across vblank. S6 must resolve skipped/coalesced ticks from that measurement; this hook assumes each call is one tick.

Tuning: rules P and R [M] (`docs/sound-d9-alloc.md`); [A] the tone's separate down/up bend ranges. Gain multiplies velocity, CC7/11, tone/program/bank and sequence gains linearly; pans add around 64 and attenuate the opposite side linearly. S2 will measure bend rounding/endpoints, default controllers and gain/pan laws. These choices are contained in the sequencer and pinned by synthetic register vectors. **S11 allocator** (`libsnd_seq.c`, the comment above `pick`). Each matching tone of a note takes its own voice while another candidate exists (with none, rule 3 can take the note's own earlier tone [?]) in `[0, reserved_voices)`, clamped to 24 (with the game's `SsSetReservedVoice(15)`, voices 0..14; 15..23 stay the game's direct effects). A voice is busy while `SsUtKeyOnV` holds it or a key on/off is still queued for it (`pc_snd_spu_pending`); busy voices are never taken. The lowest free voice (not sounding, not busy, envelope off or released to 0), else a stealing pass over the other voices, then over the same-tick voices, else the tone is dropped: rule A [M] in `docs/sound-d9-alloc.md`. Of the scripted SE capture's 81 key ons below voice 15, 28 land on the lowest voice not keyed and a fixed 6-tick release-tail model matches 52, so the tail is consistent with the capture but its length comes from the envelope model, not a measurement. The game-over capture (`snd-gameover1`) is the first with a full reservation (the jingle over the stage music): its rule figures are in "Game-over jingle (D9 S13)" below.


Before S9, `make pc-libsnd` over both recordings replayed 26,912 game calls: 3,048 returns compared, 2,871 equal, 177 acknowledged (`SpuGetKeyStatus` 85, `SsUtGetVagAddr` 92). S9 removes the 92 sample-address allowances. Those recordings are absent in the S9 workspace, so these counts are historical, not a new replay result. The `SpuGetKeyStatus` difference is now a replay limit, not a game one: since S8 the live game feeds the key shadow, which answers 1 for a keyed-on voice
as the original did; the replay keys no voice (above), so its 85 statuses stay acknowledged.

**Tests.**
- `pc_sndtest` (`src/pc/sndtest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a`, no game data, no SDL3): every stub's return and recorded arguments on hand-derived cases; `SsVabTransBodyPartly`'s count on synthetic heads built from the layout above: a body of exactly 0x800 (1 call), 0x808 (2), 0x7F8 (1), 0x1000 (2), three VAGs adding up to 0x808 (2), the smallest (8 bytes: 1), no VAG at all (1), and two bodies that mimic the game's own sizes (71 and 165 calls); two ids interleaved (the counts and the `-2`s are per bank, the bank that finishes first is not disturbed by the other); other sizes (0x1000 twice, size 0 and negative refused); the reject cases (id out of range, wrong form word, 0 and 129 programs, 256 VAGs, a file one byte below its head, a failed open leaving an open bank alone); the head untouched by open, transfer and close (Decision 3 (a)); the reserved-voice rule; the names table; a head outside `ps1ram` aborts with a message. S9 adds a three-program bank with independent sample intervals, byte-for-byte SPU contents and final-tail guards, ring reuse and copied-table retention, first/middle/last and invalid VAGs, close/reopen, all source/SPU/header bounds, and the seven measured bank body sizes (634 submissions, 627 incomplete returns). S10 adds synthetic multi-sequence timing, tone/pitch/controller, repeat/control/EOS and parser-bound vectors in `seqtest.c`; the timing reference independently integrates score deltas into seconds and rounds to sound ticks. S11 adds allocation cases in `seqtest.c`: the lowest free voice, the reservation boundary (no voice at or above 15), a release tail kept until envelope 0, sixteen notes on fifteen voices (the steal and its age order), the priority gate, the releasing voice of the lowest envelope, a queued `SsUtKeyOffV` then `SsUtKeyOnV` in one tick (and the reverse), and a one-voice reservation held by `SsUtKeyOnV` (the sequencer's note is dropped). The suite reports one line `pc-sndtest: PASS (N checks)`. `pc_sndtest --replay IN OUT` is the C side of the contract check. S12 adds synthetic replay cases (`test_replay_synthetic`: a one-program VAB and a one-note SEP built in a temp directory, no game data): the `ret` lines keep the input's call order and numbers; a `tick` line whose expected masks differ from native is traced as `mismatch` and counted; an `eos TICK ACC SEQ` expectation one tick off the native EOS is a `mismatch` and counted, the exact one is not.
- `make pc-libsnd` (`tools/pc/libsnd_check.py`; needs the probe's `build/pc/libsnd/libsnd.json`, so `make redux` and one run of `tools/pc/redux_libsnd.py`; not part of `make`, `make check` or `make pc-test`): writes the game-code calls of the recording as `replay.in` with, before each open, a synthetic head built from the probe's numbers (programs, VAGs, the table's sum, the file size) at the recorded address in a scratch `ps1ram`. For recordings containing `SsUtGetVagAddr`, the individual lengths come from matching local extracted VH metadata (programs, VAG count, file size and table sum); missing or ambiguous matches are setup errors. Only numeric `vag INDEX SIZE8` directives enter the replay file; no sample bytes or addresses inferred from recorded returns. The API-only replay also supplies explicitly synthetic empty SEQ/SEP records at sequence opens and does not advance the sound clock; it does not validate score events or EOS timing (S12's bank replay below does: `--bank DIR --trace FILE` adds `load ADDR FILE OFF SIZE` (bytes from a local file into the scratch `ps1ram`), `tick N OFF ON` (one sequencer tick with the recorded key masks; a differing native mask is traced `mismatch`) and `eos TICK ACC SEQ` (the tick the original's `SsIsEos` first saw the end; traced `want eos ... native T|none`, `mismatch` unless equal); `attr MASK ADDR PITCH ADSR1 ADSR2 VL VR [START [WANTPITCH]]` (a key event's recorded voice registers, addresses normalized to the bank; ADDR the requested SE address, START the start register and WANTPITCH the pitch register the recording saw, which the native ones must equal; the capture has no copy of the game's record, so the checker passes the recorded pitch as both PITCH and WANTPITCH); the trace ends with one `summary` line of the counts; `libsnd_check.py` judges the trace: unlisted `tick`/`se`/`voice`/`eos` differences fail, the yaml's `bank:` entries (exact count, identity digest, reason) are `ACK`, `--bank-diagnostic` only reports). It runs `pc_sndtest --replay`, and compares every return in the width of the stub's C type; the stubs that return nothing are listed as "return ignored". The original pre-S9 plain run had 2,978 game calls, 1,290 returns compared, 1,285 equal, 5 acknowledged; the exit is 0 (equal or acknowledged), 1 (`call #N name: ours X Redux Y`) or 2 (setup). An acknowledgement (`config/pc_libsnd_acknowledged.yaml`) names the count, the one value the stub may return and the reference values it may differ from (`SpuGetKeyStatus`: stub 0, Redux 1 or 3): a changed stub return with the same count is a DIFF. The probe (`redux_libsnd.py`) fails a log in which any call has no recorded return and refuses an existing output that has another hard link. Output only under `build/pc/libsnd/` (the `pc-cd` path rules). Tests: `tests/test_libsnd_check.py` (includes the whole check on a synthetic recording through the real stubs when `pc_sndtest` is built, and the bank judge on a synthetic VAB/SEP: a dropped key off and an EOS one tick off fail the command, an exact `bank:` entry is `ACK`, a wrong digest fails, a stale entry is a note, address-only and pitch-only voice differences and an SE start address are reported by kind, and SE keys replayed through `pc_sndtest`: an equal control passes, a programmed start other than the requested address's and a pitch-only difference fail the command with an `se` DIFF) and `tests/test_redux_libsnd.py` (the probe's parser, validation, analysis and runner with Redux mocked, static checks of the Lua file).

**`make pc-game` after this task.** The game's `main` now runs `__main`, the sound set-up (`Sound_init`: `SsInit`, `SsSetTableSize(4, 4)`, `SsSetTickMode(1)`, `SsSetSerialAttr(0, 0, 1)`, `SsSetSerialVol(0, 127, 127)`, `SpuSetEnv`, `SsStart`: each recorded once with the arguments Redux saw) and enters its frame loop, where it spins on `Frame_vsync_count[0] < lim` (`src/main/game.c`, `Game_run_frame_loop`): `pc-game: FAIL (no exit within 20 s: hang)`. That is the vblank (the clock's vblank callback is not driven by a game thread yet): the idle hook, M7 task 12. No `pc_missing_*` stop remains before it.

### Game-over jingle (D9 S13)

D9 step S13 (`docs/sound-d9-plan.md`; tasks `snd-gameover1`, `sndgover1-r2`). On the play path that dies (the presses
below; no START), main state 9 (`Game_over_state`) plays `m_gover.sep` at step 2 and leaves step 4 when `SsIsEos` reports the
end; `pc_game` now plays it through the HLE and the software SPU. `--trace-state` also prints `pc_game: main state S/T at
pass=.. vblank=..` on each state-9 step and `pc_game: seq 0/0 playing|ended at ...` for access 0, sequence 0.

**The sound clock needs a sink.** Without a WAV or a device the sequencer never ticks (S6), so `SsIsEos` never turns. Since
m7-pcplay2, `--no-audio` without `--audio-wav` installs a null sink (`pc_audio_open_null`, `src/pc/sdl/audio.h`): it renders the
frames due and discards them, and the sequencer ticks at the same points, so a headless death reaches GAME OVER and the title
(`config/pc_play_death.press`: the same state trace and Jev state log as the `--audio-wav` run). A headless run with neither
flag still has no sink.

**Timing** (one local and one farm run, headless with `--audio-wav`; two Redux captures with
`tools/pc/redux_libsnd.py`, byte-identical). The jingle starts at `SsSepOpen(0x8013B000, 4, 1)` on both sides
(in `pc_game` with `SsSepPlay`, in the pass that enters step 3: `seq 0/0 playing` 0 → 1). Step 4, the wait for the end,
begins 38 vblanks later, so its 402 vblanks are part of the 440-vblank playback:

| | Redux | `pc_game` |
|---|---|---|
| jingle start (`SsSepOpen`) | frame 14,889 | pass 6,767 (enters step 3), vblank 13,679 |
| step 4 (the `SsIsEos` wait) begins | | pass 6,786, vblank 13,717 (+38) |
| EOS / step 4 → 5 | frame 15,329 (start +440) | pass 6,987, vblank 14,119 (start +440; step 4 lasts 402) |
| `SsIsEos` first 0 → 1 poll gap | 86 | 84 |
| leaving GAME OVER (step 6) | | pass 7,019, vblank 14,183 |

The measured offset is 14,889 − 13,679 = 1,210 vblanks. The two known parts give 1,211: the BIOS boot against
the HLE boot (+1,512) minus LIVE pacing (−301). The 1 frame is within the stamps' uncertainty (Redux
stamps a call when its probe sees it, `pc_game` at its vblank).
`SsIsEos` is polled at another phase on each side (the table's poll gaps), so each EOS frame is known only within its
poll; only the interval is compared (440, 440). The farm run (farm-built `pc_game`, gcc 13.3, `MML_PC_MISSING=abort`):
the same passes and vblanks for steps 3 to 6, no missing function.

**Acceptance commands** (local, on the real captures; neither can succeed on a missing capture or an empty comparison, `docs/commands.md`). LOG is the stderr of `pc_game --trace-sound --trace-state --audio-wav FILE ...`:

```
.venv/bin/python tools/pc/libsnd_check.py --json build/pc/libsnd-gover.json --acknowledged config/pc_libsnd_gover_acknowledged.yaml --bank-diagnostic --require-evidence
.venv/bin/python tools/pc/libsnd_live.py LOG build/pc/libsnd-gover.json --require-evidence
```

They prove that the comparison really ran (returns, bank replay, key ons, voice records, EOS on both sides); the differences themselves stay in the figures below, and the bank replay's stay diagnostic (`INFO`).

**Live comparison** (`pc_game --trace-sound` against the capture, `tools/pc/libsnd_live.py`, local only; frame 0
is each side's `SsSepOpen`, window −420..+520): 6 of 15 key-on groups took other voices before the m7-sndalloc2-r1 rules, **1 (group 9, [?])**
after, with r2's same-tick rule too (`docs/sound-d9-alloc.md`, "Results" and "Group 9"; live 7, 11, 14). The figures below and the table's live column are the run before.

- **Calls:** Redux 2,155, live 2,148, equal per function except three SE ones (last at −92):
  `SpuGetKeyStatus` 20/21, `SpuSetKeyOnWithAttr` 20/16, `SsUtGetVagAddr` 20/16. **Order:** 2,099
  equal in (frame, function); the rest are 35 SE runs (−408..−96) and 4 transfer-pacing runs (L: live one call behind Redux through each of the two transfers, four endpoint count differences, inaudible: `docs/sound-d9-alloc.md`, "Bank-transfer pacing"; the
  `SsVabTransBodyPartly`/`SsVabTransCompleted` pairs, Redux −64/−38, live −40/−6). **Arguments:** 2,094 of the
  2,099 equal after normalisation (813 in all four raw slots, 1,281 only after ignoring pointers and slots past
  the arity); the 5 others are SE (−396, −388 ×2, −364, −92).
- **Key events, ticks 0..440:** ticks with a key mask: Redux 19, live 18. Key ons: 38 each, paired in order, 26 on the same
  voice, each live one a frame earlier (T: the stamp).
  Key offs: Redux 15 ticks, the first at +1 with mask 0x7FFF (K: voices 0-14 at the start), live 14, the first at +15 with 0x4.
- **Groups:** 15 each, sample addresses equal as multisets in every group, 27 key ons on a voice of the group's set.
  Tally (before): A ×2, B ×4, P ×4, R ×6.

The replay column is the native allocator with rules A, P, R, K under `pc-sndtest --replay` (corrected banks, below; tick = 13,369 + frame), "=" where it equals Redux:

| group | Redux (frame: voices) | live (frame: voices) | replay | rule |
|---|---|---|---|---|
| 1 | +10: 0, 1, 2 | +9: 0, 1, 2 | = | P (sample 0x6A180: Redux 0x8B1, live 0x843) |
| 2 | +11: 3, 4 | +10: 3, 4 | = | = |
| 3 | +16: 5 | +15: 5 | = | P |
| 4 | +21: 6 | +20: 6 | = | P |
| 5 | +27: 7 | +26: 7 | = | P |
| 6 | +79: 2, 5, 6 | +78: 2, 5, 6 | = | = |
| 7 | +80: 8, 9, 10 | +79: 8, 9, 10 | = | = |
| 8 | +130: 11, 12, 13 | +129: 11, 12, 13 | = | = |
| 9 | +131: 11, 12, 14 | +130: 2, 5, 14 | +130: 7, 11, 14 | A; open [?] (voice 7's sample has ended; `sound-d9-alloc.md`, "Group 9") |
| 10 | +181: 2, 5, 6 | +180: 6, 7, 8 | = | B |
| 11 | +183: 8, 9, 10 | +182: 1, 9, 10 | = | B |
| 12 | +233: 1, 4, 7 | +232: 2, 4, 5 | = | B; R ×3 (Redux 0x16A0, live 0x16A1) |
| 13 | +234: 11, 12, 13 | +233: 11, 12, 13 | = | R ×3 |
| 14 | +284: 5, 6, 9 | +283: 1, 7, 8 | = | B |
| 15 | +286: 5, 10, 14 | +285: 2, 10, 14 | = | A (Redux re-keys 5) |

Rules T, A, B, P, R and K are resolved [M] in `docs/sound-d9-alloc.md` (m7-sndalloc2-r1): T the stamp; A stealing (lowest
envelope, then the older key on, then the lower index, voices keyed in the same tick last); B the cascade A started; P and R
the pitch (the fine tune raises it, floored 1/16-semitone steps); K the end key off (every voice the score keyed). Open there:
tone priority and a second overflow in one tick (17 notes) [?].

**Replay** (separate evidence: `libsnd_check.py` feeds the capture's calls to `pc-sndtest --replay`, so the order is the
capture's; local only): 25,481 calls and 13,951 ticks replayed, 0 unexpected bank differences. SE key
ons 384/384 on the recorded voice and address; score key ons 1,273/1,273, all paired, 824 on the recorded voice (537 before `libsnd_check.py` stopped copying the sector pad into SPU RAM: `sound-d9-alloc.md`, "Results"), native 1 tick
earlier (1,271) or 2 (2). `KNOWN_SCORES` is keyed by address, bank and record count (`m_gover.sep` and `m_op01b.sep` share
0x8013B000, bank 4). The jingle ends in polled ticks (13,807, 13,809], native at 13,808. The plain replay (no ticks) differs
in 73 `SsIsEos` returns (frames 15,329-15,471: no sequencer) and 403 `SpuGetKeyStatus` returns of the known class (ours 0,
Redux 1 or 3; the shared yaml acknowledges only the scripted capture's 85, so this capture has its own list, `config/pc_libsnd_gover_acknowledged.yaml`, with those exact counts). The
jingle window (ticks 13,379-13,655): 38 key ons, 37 on the recorded voice, 14 of 15 groups equal (the replay column; the earlier 15 of 15 relied on the wrong bytes).

**Listening.** The S14 reverb unit was measured against Redux. S20 closed as an acknowledged deviation (R-Q6, 2026-11-29, `docs/sound-d9-reverb.md`). The user listens to it beside the earlier dry render (the same command writing `build/pc/gover-no-reverb.wav`, made before S14):

```
P="--press cd:9+400 START --press cd:9+700 START --press pass:4400 START --press pass:4600 UP,100 \
   --press pass:5100 CROSS,8 --press pass:5250 CROSS,8 --press pass:5320 RIGHT,8 --press pass:5380 CROSS,8 \
   --press pass:5500 UP,80 --press pass:5620 RIGHT,30 --press pass:5700 LEFT,60 --press pass:5800 DOWN,60 \
   --press pass:5900 SQUARE,8 --press pass:5980 R2,30 --press pass:6080 R2+SQUARE,10 --press pass:6200 CROSS,8 \
   --press pass:6300 CIRCLE,8 --press pass:6400 R1,30 --press pass:6480 L1,30 --press pass:6560 L2,30 \
   --press pass:6640 TRIANGLE,8"
.venv/bin/python tools/pc/game_run.py --frames 7600 --timeout 1500 $P --trace-state -- --audio-wav build/pc/gover-reverb.wav
aplay build/pc/gover-reverb.wav       # measured against Redux; S20 closed as an acknowledged deviation (R-Q6, 2026-11-29). The jingle starts near 228.0 s (vblank 13,679)
```

The WAV (about 45 MB) stays in `build/`, never in git.

### The stage score over a long run (D9 S21)

R5 (`config/pc_r5_bgm.press`, the title menu, about 190 s of the first stage's score through three loop rewinds, the pause screen, a
soft reset and the score reopened) is compared by `tools/pc/libsnd_bgm.py` (`make pc-libsnd`'s last step; a SKIP without the local
recording; `docs/commands.md`). `pc_game --trace-sound` prints a CC99 loop rewind as `pc_game: snd rewind vblank=V tick=T acc=A seq=S n=N`
(T the sound tick of the CC99 30 that rewound sequence S of access A for the N-th time since its play; the line comes at that
sequence's next event, V), and `pc_sndtest`'s bank replay as `rewind TICK ACC SEQ N` in its trace. Figures and the attribution of
every difference: `docs/sound-d9-alloc.md`, "R5 and S21" (rewinds on Redux's tick, 97.9 % of the score key ons on Redux's voice,
the stage change and the pause equal).

### Listening list (D9 S23)

**Result (user, 2026-11-10): all four files sound good** (`menu-se.wav`, `stage1-bgm.wav`, and `door-xa.wav` / `gameover-jingle.wav`
as regenerated by m7-q35abs1 after the m7-sndxadrop1 XA fix, `cd_dropped 0`).

**1.0 audio sign-off (R-Q6, user, 2026-11-29).** The user runs this listening check at the release revision.
S20 is closed as an acknowledged deviation against the Redux emulator. The archived emulator comparison
reached 151/166 RMS channel-windows within ±1 dB and 21/21 bands within ±3 dB per channel. The opening
KON gap is 735 samples on native and 747 on Redux (12 samples, 0.27 ms). The fresh Redux
capture reached 149/166, with two additional left-channel misses from changes in its dry and wet components.
The cause of those changes is open. Shifting the second KON reached 164/166. The private r4subtick2 trial replaying all 15 KONs
reached 165/165. Further S20 investigation is optional after 1.0. [S20 measurements](sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1).

Four WAV files for the user to listen to (task `m7-sndlisten1`, 2026-11-10). Each is a headless `pc_game --audio-wav` run: no window,
no sound device, the same bytes on every run (each command below was run twice and gave identical files). Each file starts at
power-on and ends a few seconds after the part worth hearing; the times below are positions in the file (minutes:seconds). `aplay`
plays from the start, so wait for the time given, or open the file in a desktop player that can jump ahead. The files are game output:
they stay in `build/pc/listen/` and are never committed. Run the commands from the repository root after `make pc-game`; each takes
about a minute.

```
mkdir -p build/pc/listen
```

**1. Menu sound effects** (`menu-se.wav`, 2:30.0, 26.5 MB). The title menu of R5's route (`config/pc_r5_bgm.press`), stopped
5 s after New Game. The menu has no music, so only the sound effects play.

```
.venv/bin/python tools/pc/game_run.py --timeout 1500 --press-file config/pc_r5_bgm.press --frames 4497 -- --audio-wav build/pc/listen/menu-se.wav
aplay build/pc/listen/menu-se.wav
```

Listen from 2:07: START at the title (2:07.4), the cursor moving down (2:10.1, 2:12.1), confirm into the Options screen (2:14.1),
two cursor moves there (2:16.1, 2:17.4), cancel back (2:19.4), the cursor moving up (2:21.4, 2:22.7) and confirm on New Game (2:24.7).
Each should be one short, clean sound, at the right pitch, with no click or cut-off. A soft tick that repeats between the presses
is the game's own (it asks for that sound itself). The script's later presses never go down because the run ends first; the
wrapper says so, and that is expected.

**2. The first stage's music past its loop** (`stage1-bgm.wav`, 3:59.0, 42.2 MB). The same route into the first stage, the player left
standing.

```
.venv/bin/python tools/pc/game_run.py --timeout 1500 --press-file config/pc_r5_bgm.press --frames 7165 -- --audio-wav build/pc/listen/stage1-bgm.wav
aplay build/pc/listen/stage1-bgm.wav
```

The stage music starts at 2:36.9. At 3:50.9 (74.0 s later) the tune reaches its end and jumps back to its loop point (the rewind
`--trace-sound` prints at vblank 13,856, on Redux's tick: "The stage score over a long run" above). The jump should be seamless: no
gap, no click, no note that hangs on or goes missing. The file ends 8 s after it.

**3. The XA streamed audio into the door scene** (`door-xa.wav`, 3:00.8, 31.9 MB). XA is the audio the game streams from the CD
(the "XA in `pc_game`" route above, stopped 5 s after the door scene).

```
.venv/bin/python tools/pc/game_run.py --timeout 1500 --press cd:9+400 START --press cd:9+700 START --frames 5420 -- --audio-wav build/pc/listen/door-xa.wav
aplay build/pc/listen/door-xa.wav
```

After New Game (2:17) the streamed audio starts at 2:23.3 (vblank 8,598) and is loud until about 2:50. The door scene (2:53.4 to
2:55.8, vblanks 10,405 to 10,545) is a quiet stretch of it. Listen for a clean start at 2:23, normal pitch and speed, and no
crackle, hiss bursts or dropouts, in the quiet part too. (The streamed audio before the title, from 0:07.6, is the same path.)
S22's original sample-clock R4b comparison and sndxa3 follow-up are in `docs/sound-d9-xa.md`.
The original scene-state start is +0.51 vblank (≈+372 samples native later), ±1 vblank; content-aligned −69 samples
is only a self-consistency check. The follow-up independently timestamps ReadS: command-to-onset start **PASS,
+9.804 samples native later**, against marked **interpreter** Redux, within the 294-sample double-speed sector.
This does not timestamp the original dynarec recording or test scene-to-command scheduling.
The sndxa4 cadence study supersedes the original fixed-anchor level FAIL (604/732): **PASS 732/732** active
100 ms channel-windows within ±1 dB and **42/42** channel-bands within ±3 dB after removing only 97 isolated
silent packet-boundary frames from the original Redux reference and choosing one waveform anchor. CD read
interrupt delivery lateness explains its roughly 59 ppm accumulated content delay; native independent-model
agreement and gains are unchanged. This is an acknowledged reference deviation under the psx-spx-first rule,
not a native sink fix. Drive-path start passes, but scene-to-command scheduling remains untested (±1 vblank)
and full scene-start acceptance unproved. Reverb stays **unverified**.

**4. The game-over jingle with reverb** (`gameover-jingle.wav`, 4:02.3, 42.8 MB). The game-over route of "Game-over jingle
(D9 S13)" above, with S20's reverb registers, stopped about 6 s after the jingle's echo dies away.

```
P="--press cd:9+400 START --press cd:9+700 START --press pass:4400 START --press pass:4600 UP,100 \
   --press pass:5100 CROSS,8 --press pass:5250 CROSS,8 --press pass:5320 RIGHT,8 --press pass:5380 CROSS,8 \
   --press pass:5500 UP,80 --press pass:5620 RIGHT,30 --press pass:5700 LEFT,60 --press pass:5800 DOWN,60 \
   --press pass:5900 SQUARE,8 --press pass:5980 R2,30 --press pass:6080 R2+SQUARE,10 --press pass:6200 CROSS,8 \
   --press pass:6300 CIRCLE,8 --press pass:6400 R1,30 --press pass:6480 L1,30 --press pass:6560 L2,30 \
   --press pass:6640 TRIANGLE,8"
.venv/bin/python tools/pc/game_run.py --timeout 1500 $P --frames 7197 -- --audio-wav build/pc/listen/gameover-jingle.wav
aplay build/pc/listen/gameover-jingle.wav
```

The jingle starts at 3:48.0 (vblank 13,679). Its notes stop at 3:55.3 (vblank 14,119), and the reverb's echo fades out by about
3:56.5. The echo should sound like a room and die away smoothly, with no click, buzz or sudden cut. The reverb is still
**unverified** against Redux: R4a remains FAIL (122/167 judged channel-windows within ±1 dB, both spectra 21/21).
The component experiment (`docs/sound-d9-reverb.md`, "R4a component attribution") uses corrected wet/dry counterfactuals: 35 wet-only, 9 both, 1 dry-only
(234.3 R), no unexplained; 44/45 pass wet replacement, which locates wet-path sensitivity
without proving a reverb-core defect; CD is zero and key offsets stay
within −10 to +32 samples. The dry-only 234.3 R difference is relative KON timing: using the measured per-note
offsets puts the dry sum within 0.1 dB (+0.078835). Attribute the 42-sample spread to Redux batching versus native
scheduling (S18 rule T) before changing it. The wet-input/history replay (`docs/sound-d9-reverb.md`, "R4a wet input and history")
leaves 235.3–235.5 L and four silent-input R tail failures after reference-input substitution; no native defect is established.
Q20's pair (`build/pc/gover-reverb.wav` beside
`build/pc/gover-no-reverb.wav`, "Game-over jingle (D9 S13)") stays the reverb against no-reverb check. Both were made before S15 (no
XA) and before S19/S20, so their jingle differs from this file's in almost every sample: compare within the pair, not across.
Until m7-sndxadrop1 this route's exit line counted `cd_dropped 308096`: from 2:34.6 to 3:24.4 the game plays 18,900 Hz mono XA, and
the SPU's CD queue (4,096 frames then) kept only 4,096 of each sector's 9,408 frames, so that stretch played in bursts with gaps
("XA into the CD queue" above). It now counts 0; the file changed only in that stretch (213,432 frames differ, the jingle and every
other frame are the same), and the other three files are byte-identical to before.

## Software SPU (D9)

D9 steps S3, S4 and S5 (`docs/sound-d9-plan.md`): the core of the software SPU, its ADSR envelope and its mixer, written from psx-spx "SPU" alone (no other implementation
was read, no Sony library code, no disc bytes). It is integer only and deterministic, keeps its state native (`NATIVE_ONLY`, C3)
and never reads `ps1ram`: a caller hands it bytes and SPU byte addresses (`u32`, 0 .. 512 KiB - 1). The S9 libsnd VAB HLE now writes bank bodies through `src/pc/spu/spu.h` at the game-supplied bases, keeps a copied length table, and returns sample byte addresses. It uses the existing checked RAM/DMA-span APIs; no S3 source changed. S10 now builds sequence voice events on that storage through the S3 interface; S8/S11 add shared voice ownership and direct effects. S9 itself does not key on or allocate voices.

**Layout.** `src/pc/spu/` (in `libpcrt.a`): `spu.h` (the interface and its constants), `spu_ram.c` (the 512 KiB sound RAM,
the checked CPU and DMA writes and reads), `adpcm.c` (the SPU-ADPCM decoder), `voice.c` (the 24 voices), `adsr.c` (S4: the envelope, `adsr.h` its header, internal to `src/pc/spu/`), `mix.c` (S5: the volumes, the CD input, the mix and
`pc_spu_render`), `reverb.c` (S5: the reverb stub). Test:
`src/pc/sputest/`.

**Implemented.**
- Sound RAM: `pc_spu_write` / `pc_spu_read` copy a span only when all of it lies inside 512 KiB (else -1, nothing copied);
  `pc_spu_dma_span` / `pc_spu_dma_write` move whole 64-byte DMA blocks, the last one padded from the caller's buffer.
- ADPCM (`pc_spu_adpcm_decode`): the 16-byte block, 28 nibbles low nibble first, shifts 0..12 (13..15 act as 9), the five
  filters of "Pos/neg Tables", the rounding `+32` and the clamp to 16 bits, two history samples carried across blocks; the
  flag byte is returned.
- Voices (`pc_spu_voice_set`, `pc_spu_key_on`, `pc_spu_key_off`, `pc_spu_voice_state`, `pc_spu_voice_step`): the start,
  repeat, pitch, volume and ADSR registers (addresses rounded down to 8 bytes); key on by mask (current address = start,
  ENDX cleared, attack from level 0); the flag codes 0..3 (Loop Start latches the repeat address, Loop End sets ENDX and jumps
  to it after the block, code 1 also forces the release at level 0); the 4.12 pitch counter with the step clamped to 4000h;
  the 4-point Gaussian interpolation with psx-spx's 512-entry table, its history carried across blocks.
- Envelope (`adsr.c`, step S4; `voice.c` keeps one `PcSpuEnv` per voice and ticks it once per `pc_spu_voice_step`, before the
  sample is multiplied: `out[1] = (sample * level) >> 15`): attack, decay, sustain and release from the ADSR1/ADSR2 bit
  fields, linear and exponential, psx-spx's envelope pseudocode for the step and the counter increment (shifts below 11
  scale the step, 11 and up divide the increment; the exponential increase above 6000h at a quarter, at shift 10 half and
  half; the exponential decrease scaled by the level), the sustain level `(N+1)*800h`, the rates that never step (attack and
  sustain rate 7Fh, release shift 1Fh), the clamp to 0..7FFFh. Key on starts attack at level 0; key off sends attack, decay
  or sustain to release; flag code 1 sets release at level 0; release reaching 0 ends the voice's envelope (phase OFF).
- Volumes (S5, `mix.c`): the voice volumes (written through `pc_spu_voice_set`, `PC_SPU_SET_VOL`) and the main volume
  (`pc_spu_main_volume`) in psx-spx's register format (`PC_SPU_VOL_*`). Direct mode (bit 15 clear): the level is the
  register shifted left by one (-8000h..+7FFEh), applied from the next frame. Sweep mode (bit 15 set): linear or exponential,
  increase or decrease, phase negative, shift and step, starting at the current level and stepped by `pc_spu_sweep_tick`, the
  line-by-line form of psx-spx "Envelope Operation depending on Shift/Step/Mode/Direction" (the ADSR envelope keeps its own
  step in `adsr.c`; the two differ in rounding, see the deviations).
  `pc_spu_volume_level` reads the current levels (VOLX, MVOLX).
- CD input (S5): `pc_spu_cd_input` queues stereo frames and sets the CD volume (AVOLL/AVOLR, plain signed 16-bit); each
  rendered frame takes one queued frame. No CD drive model: the caller (the CD/XA side) hands it samples.
- Mix (S5, `pc_spu_render(out, frames)`): per 44,100 Hz frame, in psx-spx's state-machine order (voice 0, the CD input,
  then voices 1..23), each voice steps once (`pc_spu_voice_step`, which returns its envelope level ENVX), its raw sample
  `out[0]` is multiplied by its effective volume `(ENVX * VOLX) >> 15` (`(sample * eff) >> 15`, clamped; the order psx-spx
  "ENVX" gives), the CD frame times the CD volume is added, the sum is clamped to 16 bits once, multiplied by the main
  volume and clamped again. The key-on mask and ENDX are untouched by the mixer.
- Reverb (`reverb.c`, step S14): the psx-spx unit in sound RAM, fed by the voices whose send was latched at their key on
  (EON and SPUCNT bit 7, [R] below); its output joins the sum before the main volume (`docs/sound-d9-reverb.md`, with what is
  not yet measured).

**Render contract (for S6, S7).** `pc_spu_render(int16_t *out, unsigned frames)` writes `frames` stereo frames at
44,100 Hz, interleaved left, right, signed 16-bit; `frames` 0 or `out` NULL does nothing. It is integer only and reads no
host time: the same sequence of calls gives the same samples on every host. The caller decides how many frames to render
and when: S6 (the frame clock) owns the number of frames per video frame and calls it; S7 (SDL output) only queues the
buffer it returns. `pc_spu_voice_step` stays for tests that step one voice. `pc_spu_reset` also clears the mixer, the CD
queue and the reverb settings (the main volume is 0 after a reset).

**Placeholders.**
- Reverb: implemented (S14), not yet measured against Redux (`docs/sound-d9-reverb.md`).
- Not modelled at all: the pitch modulation (PMON), the noise generator, the capture buffers, external audio (BVOL) and
  the SPUCNT enable and mute bits.

**Sources.** psx-spx: "SPU Overview", "SPU Memory layout", "SPU ADPCM Samples" (the block, "Flag Bits"), "CDROM XA Audio
ADPCM Compression" (decode_28_nibbles, "Pos/neg Tables", the reserved shifts), "SPU Voice Registers" (SSA, LSAX),
"SPU ADPCM Pitch" ("Pitch Counter", "4-Point Gaussian Interpolation" and its table), "Voice Flags" (KON, KOFF, ENDX), "ENVX";
"SPU Volume and ADSR Generator" (for S4 the ADSR1/ADSR2 fields, the sustain level, the envelope operation pseudocode,
"Exponential Increase is a fake", the all-ones rate, "release ends at 0"; for S5 VOLL/VOLR, MVOLL/MVOLR, "Sweep Volume Mode", "Envelope Operation depending on
Shift/Step/Mode/Direction", VOLX, MVOLX), "SPU Control and Status Register" (AVOLL/AVOLR) and "SPU Internal State Machine
from SPU RAM Timing" (the voice order), "Flag Bits" (code 1 "Force Release and set ADSR Level to Zero").
One PCSX-Redux run (black box, never its source): the DMA block size (`docs/sound-d9-study.md`). Each source file names its
sections; a choice psx-spx leaves open is marked [A] in the code.

**Acknowledged deviations.** Choices where psx-spx is silent, incomplete core features, and reference differences kept:
- The DMA block is 64 bytes: observed in PCSX-Redux (1,120 logical bytes moved 1,152), not given by psx-spx.
- [A] Filters 5..7 decode as filter 0 (psx-spx lists 0..4 only).
- [A] The ADPCM "/64" is a floor (an arithmetic shift), as in the XA decoder (`src/pc/cd/xa.c`).
- [A] A block read that starts in the last 15 bytes of sound RAM wraps to address 0.
- [A] ENDX is set when the Loop End block is left, together with the jump.
- [A] The decoder and interpolation history restart at zero on every key on; the repeat address is kept until a Loop Start
  block replaces it.
- A voice never keyed on is silent (its step writes zeros).
- The Gaussian sum is clamped to 16 bits as a guard only: the table's four-entry sums are 7F7Fh..7F81h.
- PMON, noise, captures, external audio and the SPUCNT enable and mute
  bits absent.
- [A] Where the mix saturates (psx-spx gives the products as `>> 15` but not the clamp points): each voice product and the
  CD product are clamped to 16 bits, the 32-bit sum is clamped once, then the main-volume product is clamped.
- [A] The CD input joins the sum after voice 0 and before the main volume, as the state machine lists it.
- [R] The reverb send is latched at each key on's sample and held to the next key on (user ruling 2026-11-27, m7-r4latch1):
  the voice's first frame after `pc_spu_key_on` takes its EON bit and SPUCNT bit 7 (`pc_spu_voice_latch_sends`), so the
  same tick's EON store counts; a later EON store or a key off does not change it. Redux-attested (m7-r4ref1: its whole R4a
  capture replays exactly under this latch); psx-spx's EON text gives the routing only. `docs/sound-d9-reverb.md`, "The
  reverb send: key-on latch".
- The reverb unit saturates only what it writes to memory and its output (psx-spx); its intermediate sums (the reflection
  sum before the IIR, the comb sum, the APF working values) stay unclipped, though Redux clips some (user ruling 2026-11-27:
  no intermediate saturation; `docs/sound-d9-reverb.md`, "Rules").
- [A] Each volume clocks once per frame, before its level is used.
- [A] The sweep counter restarts from 0 after a step and on every register write (psx-spx does not say how it wraps).
- [A] In the volume sweeps (`mix.c`) the pseudo-code's divisions (`/4`, `/2`, `*Level/8000h`) truncate toward zero (the
  ADSR envelope's exponential decrease rounds down instead, below); the "phase negative" exponential
  decrease is not special-cased; the 0x76~0x6A rate oddity psx-spx mentions is not modelled.
- [A] The CD input queue holds 18,816 frames (two sectors of 18,900 Hz mono XA at 44,100 Hz; 4,096 until m7-sndxadrop1); an empty
  queue gives silence, a full one refuses more (no drive timing).
- Redux reference XA cadence (m7-sndxa4): its CD read interrupts accumulate delivery lateness, inserting 97 isolated
  silent frames on a 2,352-frame packet lattice in the inspected original S22 sustained-content interval (95 in the
  judged span; about 59 ppm; interpreter control
  about 184 ppm). Native keeps the documented sample clock/zigzag path and does not imitate those gaps. With only
  reference packet-gap compensation and one global content anchor, S22 level passes 732/732 RMS and 42/42 bands
  at the original tolerances (`docs/sound-d9-xa.md`). Drive-path start only passes; scene-to-command scheduling is
  untested (±1 vblank), so whole-scene start acceptance remains unproved. No production change.
- [A] The main volume and the CD volume are 0 after `pc_spu_reset` (the game sets them: `SsSetMVol`, `SsSetSerialVol`, D9 S8).
- [A] Envelope: the step and the counter increment are worked out afresh every tick from the current level; bit 15 of the
  counter is cleared when the level steps; each phase starts its counter at zero; the exponential decrease rounds down
  (toward minus infinity), so a slow release still reaches zero; the tick tests the transition for the phase that supplied
  its step. At a sustain threshold of 8000h, decay still has its own tick. [M] The disc v3 console probe with decay shift zero
  observed 7FFFh at +4 and 3FFFh by +8 (R-Q3, `docs/sound-d9-reverb.md`). Sustain holds until key off, at
  0 or at 7FFFh alike; key off in release or off changes nothing (the release is not restarted); decay's 4-bit shift never
  reaches the never-step rate, release's shift 1Fh does; the envelope ticks before the sample multiply.

**What S8 reads.** `pc_spu_voice_state` (`envx` 0..7FFFh, `phase` `PC_SPU_PHASE_OFF/ATTACK/DECAY/SUSTAIN/RELEASE`, `endx`)
is what the libspu HLE's `SpuGetKeyStatus` reads beside its key shadow. S8 (`libspu1`) answered from the shadow alone, because the
recorded runs read ENVX 0 at all 88 status calls while the status was 1 on 83. That ENVX came from a register file without the
live envelope. Since S19 [M] (R2 `r2_ks`, `docs/sound-d9-study.md`, "R2 fixture observations") the answer is the written key ×
ENVX: 1, 3 (keyed, ENVX 0), 2 (released, ENVX above 0) or 0, and -1 for an empty mask. S8 also
writes the main volume (`pc_spu_main_volume`) and the CD volume (`pc_spu_cd_input` with no frames; `pc_spu_cd_volume` reads
it back for the audio sink) and stores the reverb settings (`pc_spu_reverb_set`).

**Tests.**
- `pc_sputest` (`src/pc/sputest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a`, no game data, no SDL3; one line
  `pc-sputest: PASS (N checks)`): every ADPCM block is built by hand. The decoder on hand-worked cases (all nibbles, every
  shift, the five filters with the floor and the clamp) and against a second decoder written independently in the test
  (divisions with an explicit floor, its own filter table) over chains of pseudo-random blocks for all 16 shifts and 8 filters;
  sound RAM bounds, DMA rounding and padding, short sources refused; the voices: an impulse through the interpolation reads
  psx-spx's table entries back (also across a block boundary), the four flag codes with the Loop Start latch, ENDX and the
  code-1 release, the pitch counter (several pitches, the 4000h clamp), key on / key off by mask (bits 24..31 ignored), bad
  voices and addresses, alignment, the wrapping block read, the voice step's determinism (`pc_spu_voice_step` alone, a long
  run twice) and `ps1ram` left untouched; the
  envelope: each phase in both modes with hand-worked levels and tick counts (shifts around the 10/11 boundary, the
  exponential knee at 6000h, the floor of the exponential decrease down to zero, the never-step rates, sustain levels
  from 0 to 15, key off in every phase, code 1 under a release that never steps, the output multiply) and a sweep of rate fields
  against a small reference model written independently in the test.
  The mixer (S5) against a small reference written independently in the test (its own register decoding and envelope step):
  two voices summed with fixed volumes, negative volumes, the clamps, the main volume, a hand vector of the envelope/volume
  order (`(ENVX * VOLX) >> 15` before the sample, a negative volume included), the CD input (volume, queue, underflow, the
  full queue, the ring wrapping past its end, a reset with frames pending), the reverb settings read back with no
  effect on the output, an empty render, the linear and exponential sweeps (increase, decrease, phase negative, all-ones
  rates, the restart on a write), a sweep on a voice, and the mixer's determinism (stereo, three voices, sweeps on voices and
  the main volume, CD input: one 6,000-frame call, the same in uneven chunks, and one call again, all identical).

## Function coverage

Which functions the game executes on its way to the title screen, the New Game menu and the first stage, as a repo tool
(`tools/pc/redux_fncov.py`, `redux/fncov_probe.lua`; `docs/commands.md` has the command row, `docs/emulator.md` "Function coverage probe" the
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
function to the title screen, `Title_menu_tabs_draw` (1,364 bytes), the one the menu's single flag frame already shows.** The four asm functions
that appear after the CROSS with the title overlay still loaded (`Load_screen_task` 132, `Load_screen_begin_step0` 256, `Load_screen_step_grey_overlay` 476,
`Load_screen_quads_init` 192 bytes) belong to the stage load. The first stage adds 75 functions (70 asm, 27,568 bytes), 43 of them in `st00`.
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
`Game_run_frame_loop`, the game's `main`) and `--root NAME` if given. Every undefined symbol reached is classified:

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

[M] Today (`make pc-game`): `pc-game: stopped at pc_missing_func: Cd_state_read_range (0x8001B89C, 688 bytes asm)`. The boot rung and the title's 14 st01 functions run as C (the overlay lookup of "Overlays" serves them). The stop before it, `CloseTh` on the running thread (`Thread_exit`, a task ending itself, called from the fade task `Fade_task`), is fixed in the kernel HLE ("Kernel and events"); the one before that was the HLE's stop for `ratan2(0, 0)`, which the original does not have: it returns 0 there ("libgte set-up and libsys").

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

### Typed twins

[S] A handler address in disc or overlay data is called through `PS1_FN(T, v)`, and `tools/tablecheck.py` checks that the C definition of the handler has exactly the type `T`
(a call through another function type is undefined on the host, an empty body or not). One function can be reached by dispatchers of different types:
`Scene_idle_handler` (`src/main/scene_script.c`, empty, no C caller) is the filler entry of 95 handler tables in 23 overlays, called as `void(StgRec *)` (51 tables, 17 overlays),
`void(TitleCtl *)` (38 tables, 5 overlays: st03, st05, st06, st07, st13) and `void(s32 *)` (6 tables, st0f). Every overlay has one dispatcher type for it. The PS1 passes whatever
a0 holds, so one definition serves all; the PC has **one definition per type**:

- `Scene_idle_handler(TitleCtl *)` stays the main function (the R4 table maps the address to it), and `src/pc/runtime/fntwins.c` defines the twins `Scene_idle_handler_stg(StgRec *)` and
  `Scene_idle_handler_s32(s32 *)` and the table `pc_fn_twins` (`PS1_FN_TWIN(fn, twin)` in `fntwins.h`: a function, its twin; the kind of a twin is its own type, and a twin of a type with no kind in `PS1_FN_KIND_LIST` is a compile error).
- `PS1_FN(T, v)` is `pc_ps1_fn_as(v, PS1_FN_KIND(T))` (`include/ps1ptr.h`): the kind of a call type is 1 for `void(StgRec *)`, 2 for `void(s32 *)` and 0 for any other type (decided at compile time by
  `_Generic` on `(T *)0`; `struct StgRec` is the tag of `StgRec`). `pc_ps1_fn_as` (`src/pc/runtime/r4.c`) is `pc_ps1_fn`, then, for a kind other than 0, the installed twin of that function for that
  kind, if there is one; with no twins installed (`pc_r4_install_twins`, which `pc_game`'s `main` calls after the R4 tables) or no twin for the pair it is `pc_ps1_fn`. The cost is a scan of two entries on
  the calls of those two types. The PS1 `PS1_FN` is unchanged (`((T *)(v))`, `make check`).
- `tools/pc/pc_check.py`'s parse pass reads C99 only, so it preprocesses with `-DPS1_NO_GENERIC` (kind 0); its compile pass has the real macro.
- `tools/tablecheck.py` preprocesses `fntwins.c` for the PC and reads the entries of the `pc_fn_twins` initializer (a comment, a disabled `#if` branch or a registration elsewhere counts for nothing) and the twins' parameter types; a twin counts only if its type has a kind in `PS1_FN_KIND_LIST` (`include/ps1ptr.h`, preprocessed too: the one list `PS1_FN_KIND_OF` is built from), and only a `PS1_FN` call is excused (`-DTABLECHECK` makes `PS1_FN` a visible `ps1_fn_mark` cast in the parse; a plain cast or a declared pointer element does not select a twin; the mark is tagged with the `PS1_FN` type and travels with the address through a local's initializer or assignment, each resolved word keeping the type of the `PS1_FN` that produced it, which must equal the call type: a word reached by a plain cast on another path stays a finding): a main function reached by a `PS1_FN` call of a type that one of its twins has is not a finding (the 57
  findings of the title-typed definition are gone; every other finding is unchanged, and a new dispatcher type that reaches the filler is a finding again until it has a twin).
- Test: `src/pc/functest/fntwins.c` (`pc_functest`, name `fntwins`): a private R4 table with the filler's address and the real twins installed; each of the three types gets its own function and the call runs
  (the argument is a null pointer: nothing is read), another type (`void(u8 *)`) and another address get the table's function, no twins installed gives the table's function for every type, the types of
  the three definitions are the types of `TitleFn`, `StgFn` and `void(s32 *)`.

**Why this and not the others.** A dispatcher-side guard (`PC_HOOK` skipping the call when the target is the filler) would edit 18 overlay dispatchers (several are being converted in parallel) and
a PC-side `if` in each; a per-overlay twin table in the overlay's R4 table cannot work, because `pc_ps1_fn` does not know the caller and two overlays of different types are loaded at once (a stage and a
SHL); a tablecheck exception without twins would leave the PC calling the title definition through the other types, which is the undefined call the tool exists to remove. The kinds are the call types of
`StgRec` and `s32`; a function that needs a twin for another type adds an entry to `PS1_FN_KIND_LIST`, a definition and a line in `fntwins.c`.

A twin can also be of an **overlay** function: `st11:Stg_spawn_clozer_entry_flag_records` (`src/ovl/st11/area_spawns_and_near_actors.c`) returns `s32` (the matching body; as `void` it differs by 2 lines) and is reached through `D_80109944`, called as `StgFn`. `fntwins.c` declares its prefixed symbol `st11__Stg_spawn_clozer_entry_flag_records` (the name `ovl_link.py` gives it; the runtime is linked with every overlay), defines `func_80100578_stg(StgRec *)` that calls it and drops the result, and registers `PS1_FN_TWIN(st11__Stg_spawn_clozer_entry_flag_records, func_80100578_stg)`. `pc_ps1_fn_as` compares the entry with the function the R4 table of the loaded overlay answers with, so the twin is chosen only while st11 is loaded at that address. `tools/tablecheck.py` excuses a `PS1_FN` call of that type for an overlay function by the `<id>__` name of the unit it checks. Test: the `fntwins` functest.

### Overlays

[S] All 44 overlays are linked into `pc_game` (M7 task 14, D-M7 item 2); no code is loaded into a window. What exists:

- **Build** (`tools/pc/configure_pc.py`, `tools/pc/ovl_link.py`). `split_overlays` separates `src/ovl/<id>/...` from main's sources: main's go into
  `libgame.a`, each overlay is one object `build/pc/ovl/<id>.o`, in `libpcovl.a`. `ovl_link.py` runs `ld -r` over the overlay's objects, then
  `objcopy --redefine-syms` prefixes every global the objects define and every undefined reference to a function of the overlay's own ELF
  (`build/us/ovl/<id>.elf`: the function is still asm, and the closure's stub carries the prefixed name) as `<id>__NAME`. Every other undefined symbol
  (main's functions, the runtime, libc) and every overlay *data* symbol stays as it is. No source change, no `-D` renaming. A name that already
  carries the prefix, or an id that is not `stNN`/`shl_NN`/`support`, is exit 1.
- **Data** is in `ps1ram`, not in a native copy: `gen_syms.py --overlay-elf` (repeatable; the 44 overlay ELFs) adds the data symbols the main ELF does not have
  (`St01_pool_20_handler_rows`, ...) to `syms.ld` by the same four rules, unprefixed. The 2,947 names defined by more than one overlay are all at one address each;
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

## Option table

Every setting of a 2.0 feature is one row of `src/pc/features/options/option_table.c`, in the order the options page will show them
(design: `docs/design-2.0/options-menu.md`). `[options]` in the config file, `--option KEY=VALUE`, `--list-options` and the options
pages all read that table; a feature asks `pc_option(PC_OPT_...)` and keeps no setting of its own.

* **Default and off.** `fallback` is the row's default and `off` gives the 1.0 behaviour. For rows with
  `PC_OPTION_FOLLOWS`, `pc_option_default` resolves the value until the player chooses. The row's `player` field
  selects control scheme 2.0, enables all Game toggles including `game.pause_background` and sets `controls.button_pictures`
  to Auto for players. Developer runs use original controls, disable those toggles and show the shapes.
  `pc_main.c` says which it is, once (`pc_option_player_start`): `--play`, the launcher or no arguments is a player.
  `--list-options` prints the player's. A tool with `--play` that replays or compares names 1.0's values itself (`tools/pc/original.py`).
  `graphics.fix_flicker` defaults to On for players with either renderer (FLICKER-Q1). Developer runs keep Off
  with Original and On with High resolution. A saved choice always takes precedence.
  (The user, 2026-12-25; m7-padcross20a; GPU-Q3 for the developer run; decided in `pc_option_default` alone.) `original.options(renderer="original"|"vulkan")` names the developer run's for a tool with `--play`, together with `--renderer` itself (the caller cannot name one and forget the other; a required keyword), and `original.checked(command)` refuses a command that lacks either or pairs them otherwise; `tests/test_original_callers.py` reads every caller's real command and counts the callers by search (m7-padcross20afix1: the Vulkan replay of `backdrop_play.py` had lost Fix flicker, and `win/vk_run.py`, whose two runs both draw with the original renderer, had gained it). The config file gets a key only when the value is changed, to 1.0's way too.
* **Greyed rows.** A row whose feature is not built (`built` 0), whose `needs` row is off, or whose `pc_option_set_check` refuses the value
  has a reason (`pc_option_reason`, `pc_option_value_reason`) and reads as `off`; the stored value is kept.
* **When a change applies.** `now`, when the options page closes, at the next area load, or at a restart. `pc_option_set` stores;
  `pc_option_moment` puts waiting values into force. `pc_option_pass`, called at every top of the frame loop through
  `pc_hooks_set_features_pass`, finds the area load in the game's state and step bytes: states 0 to 2, and steps 3 to 6 of play (3).
  `pc_option_on_change` tells a feature when what `pc_option()` reads changes, start-up included: nothing is told before `pc_option_start`,
  which makes one call for each row that does not read as `off`, whether its value was stored before or after the handler was installed.
* **Values kept elsewhere.** `setting` names an existing config key (Display, Scaling, Filter); `game_byte` is room for the game's own saved
  settings in `Game_work`, which the same page will show. No row uses `game_byte` yet.
* **Command line.** An unknown key or value is a usage error (exit 2); a greyed one is accepted with one warning line. Developer runs do not
  read the config file and start with every feature off, also those that are on for a player.

`graphics.fix_flicker` (`src/pc/features/fix_flicker/`) takes the 11-bit wrap (R14) out of the software renderer
(`gpu_soft_set_offset_wrap`, `docs/design-2.0/flicker.md`, F4). `tools/pc/wrap_compare.py` compares the two drawings over the replays.

`game.fast_loading` during stage or area entry sets what `--cd-timing off` sets ("The default since 2026-11-11"). `--cd-timing`
fixes the timing of its run: the config file's `game.fast_loading` is then ignored, and giving both on the command line is a usage error.
Tests: `tests/test_option_table.py`.

### Options pages

The pages Controls, Graphics and Game in the game's Options screen: [pc-options-pages.md](pc-options-pages.md).

## Options together

`make pc-options-test` (`tools/pc/optionpairs.py`) runs the real game with the 2.0 options as a player sets them: each value alone, then a
set of rows in which any two values of two options meet at least once. The options, their values and what is greyed come from the program, so
a new option joins by itself; the test stops until `src/pc/features/options/option_checks.yaml` says what the option may change.

A player who has chosen nothing no longer has everything off (scheme 2.0, run and shoot, fast loading, save anywhere, the play timer, skip
cutscenes and mash text are on), so a row does not start from the defaults: it starts from **the off values**, the value of each option that is
1.0's behaviour. The recorder prints them from the option table (`optionpairs: off KEY VALUE`), and the settings file of a run names every
option: the row's own values, and off for all the others. The rows are `everything off`, `the defaults` (a player's, one row of several options,
judged as any such row), each value alone, and the pairs. "Without an option" always means: with that option off. The kinds:

* **draws only:** memory, clock, sound and saves are the same on every pass as without it, and the pictures are not.
* **changes time:** the same state at the marks of the routes, the waits left out.
* **changes play:** nothing on a route where it is not used, and nothing before the moment it is first used. From there on a test its entry
  names for that route judges the very row that was played: it gets the row, its settings and its recorded runs (`tests/optionpairs_rows.py`).
  An option without such a test, or two used on one route whose tests do not say they judge them together, is a failing `GAP` in each row.

A row of several options is compared with less of itself: without its drawing options (the rest has to run the same on every pass), without
those and the ones that change time (the same state at the marks), and without each option in turn, where something has to change, or the others
have switched it off. It may drop no more sound than the defaults and its own options alone. On a route where an option that changes play is
used, its test says where the game has to be, not the mark.
A value that is as the default on the test's machine is named under `same` in its entry (`button_pictures=auto`: no controller is connected).
It then has to run as the default does, pictures too, and is printed as not covered where it differs. A drawing option that shows nothing beside one
value of another option says so under `hidden` (`filter=linear` beside `upscaler=fsr1`): there the pictures have to be the same, everywhere else they may not.
A drawing option may say under `seen` on which routes it is in the picture, and from which moment (the sight's colour, size and opacity on `look`, from the
pass at which the hands first move the mouse): there the pictures have to be other ones than without it, and none before that moment. Under `pairs` it names
the values that stand in the rows of several options (the sight's colour: `pink`, the last of the table; its opacity: `10`; Resolution: `4x`, the largest that
Steady models and Smooth edges both work with, and `display`, which follows the window); every value still runs alone,
and the others are printed as not covered beside other options. `beside` in `pairs` names the value of another option beside which every value
stands in a row all the same (Resolution beside 60 FPS: the copies its pictures in between are drawn into grow with the factor).
An option that changes play may name under `once` another option's value beside which some fields differ on one single pass where it is not used
(`scheme=2.0` beside `skip_cutscenes=on`: OK is held for three seconds one pass later); a second pass or another field is a finding.
A message names the keys of the keyboard where it showed a button's picture (`src/pc/features/key_names.c`; the test has a keyboard and no controller, so in
every row): the place, the piece of the font page and the width of the message's own sprites are rewritten in the game's memory. Which keys are named follows
the bindings, so with scheme 2.0 a line stands elsewhere from the first message on, long before the scheme is used (found on `ruin` at cd:20+26: one byte of a
sprite's place). The recorder takes each sprite as the game wrote it (it wraps `pc_hook_key_name`, as `tests/pc_options_live.c` does: a copy at the hook's call,
compared when the message is whole), hashes the memory of every run with those four fields put back wherever a word still holds what the
names made of it, and counts the words in its end line (not judged: the count follows the number of passes). Any other field of a sprite, and what anything
else than that hook wrote, is judged as it is.
What a press file cannot say, a route's `hands` do: a key held or tapped, the left mouse button, the mouse moved, the right stick (`config/pc_options_*.hands`,
real SDL events and a virtual controller). One line there is no hand of the player: `spray SPEC,DX` calls the game's own `Stage_pickup_spray`, `DX` units
beside the player, at the top of the moment's first pass, as a fight leaves drops (the route `drops`, for Drops last longer; it draws `rand()` the same in every run).
Every run also writes the trace of its drops (`pc_game --drop-trace`, "Drops last longer"), which the test of that option reads. `turn` moves the mouse until the player faces a heading, whatever a count turns; one that does not get there is a finding.
A picture shown while Skip cutscene runs a scene fast is not counted: it is black, and how many there are depends on the real clock. The window is 960x500 and not 4:3, or Scaling would show nothing.

**What a row is held to besides its own entries (m7-pairsdist20afix1).**
- *A pair is left out only after it was tried.* Before two values go to the `never together:` lines, the program is asked about them beside what
  the two need, in a full row, and beside each usable value of every other option; the line says how many settings were tried. The program is
  asked with the size of the test's window, so `Resolution = display` answers as it does in a run (3x there). Steady models beside Original
  with Smooth edges, and beside `display`, are rows of the list; 8x beside Smooth edges stays refused (the program greys it).
- *The scale really shown.* The recorder writes a line whenever a picture comes to the window in another way than the one before: the scale it
  was shown at straight from the High resolution renderer (0: from memory), how many times larger Smooth edges had it drawn, its size, the size of
  its place in the window, and whether the frame loop called it a picture of the game. A picture of the game has to come straight from the
  renderer, and whatever comes straight from it has to be at the row's Resolution (`display`: the smallest whole scale that covers the place),
  with Smooth edges' factor. A renderer that had no room for 8x and went on at 3x keeps `8x` stored and chosen; this line is what finds it.
  The start-up text and black pictures come from memory with every renderer; a run with the renderer and no picture of the game fails.
- *FSR 1 and Filter by the place in the window.* FSR 1 draws only where a picture's place is larger than the picture in both directions; where
  it is not, Filter draws as without FSR 1. The recorder hashes the pictures of the two kinds apart, and each kind has its verdict: among the
  larger places FSR 1 has to be seen and Filter beside it not; among the others Filter has to be seen and FSR 1 not. A row with the renderer at
  4x has both kinds (the start-up text from memory, then 1280x960 into 666x500).
- *The pictures in between.* At 60 FPS the finished passes come a vertical blank earlier too, so pictures that differ from those at 30 do not
  show that one between two passes was drawn. The recorder counts them, by the presenter's own word for each picture it showed: a row with
  60 FPS has to have some on one of its routes, and a run without it none (m7-pairsjoin20afix1; planted: `--mutant halfway`).
A row with the High resolution renderer (`graphics.renderer=high`; the program of `make pc-options-test VK=1`) runs in a window on SDL's offscreen video driver,
which Vulkan shows; the recorder reads its pictures back from the presenter (`pc_video_vk_shown`), every 31st as from SDL's renderer. Such a run has to say
`pc_game: renderer=vulkan (DEVICE)` and may not fall back, and a run of any other row may not have drawn on it. A line that a renderer gave up is a finding in every row.
On a graphics card (the whole set's rows with that renderer: a `--gpu` job, `tools/pc/gpu_run.py --screen 1024x768 --window-manager -- make pc-options-test VK=1 ...`;
`docs/mjs.md`, "GPU jobs") the same rows have a real X11 window on the job's hidden screen instead, and `gpu_run.py`'s own rule judges each run as well: drawn and shown
on the card from its start to its end. The screen is asked for in SDL's 1024x768, so that full screen, stretch and Resolution = display mean there what they mean without a
display. The programs the tool starts only to ask which values are greyed (no disc, so no window and no frame) start the card too and say so; they are noted as questions, by their
whole command line, and are no runs. A `--gpu` job that starts such a row without `gpu_run.py` is refused: nothing would check where it was drawn. A row is compared
with its smaller rows inside the same job, so both sides of a comparison of pictures are drawn by the same driver.
The routes and their marks are `config/pc_options_routes.yaml`. Every press and mark is a `cd:N+K` moment ("Scripted input"), because a run
that loads faster is at another pass at the same place of the game. A mark also says what the route shows there (`"cd:11+300 area=2"`), checked in
every run, the defaults too. A route starts with the common card, or with one of its own (`card:`, made by the
game on the way from a new game): `arrival` needs a save before the story begins, or the scene Skip cutscenes is judged on (stage 03, scene 08) does not run. The
opening is START's own skip with either setting, so on every route from New Game a run with that option has to be as without it (m7-pairsjoin20afix1).
What a wait moves is left out of the comparison: everywhere (`waits:`), or at named marks of one route
(`unequal:`), a field or bytes of the player's or the game's record (`player+0xA..0xB`), each with its reason. The recorder (`tools/pc/optionpairs_observer.c`) is linked into the built
program; it hashes the memory at every top of the frame loop and reads every 31st picture back from the window. The tool holds its own list of
the 60 fields of a pass and their forms: a field missing, unknown, twice or of another form is a `GAP`, also when every run agrees on it.

`QUICK=1` runs each option alone, without the routes that go on from another route's save (named as not covered). `SAN=1` with `--runs-only` runs each row and compares it
with no other: only what the run itself shows is looked at (sanitizer lines, the end, the presses, the marks where no used option may move them), and the last line says `runs only`.

**It does not see:**

* the values inside a range (ends and default only), the values an entry's `pairs` leaves out beside other options, and three options that fail only together where no row holds all three;
* whether a picture is the right one: only that a drawing option changes some picture, somewhere on the routes or where its `seen` says, also beside the others;
* what the sight of scheme 2.0 itself leaves in memory when it looks for the place a shot would hit (`src/pc/features/aim/crosshair.c`): the sight is
  there with every colour, size and opacity and cannot be switched off beside the scheme, so no row is without it. That is the crosshair's own test (`tools/pc/crosshair_join.py`);
* at the marks of an option that changes time, the rest of the memory (it holds the clocks): compared are the story flags, the stages' piece
  states, the player's and the game's records, the list of enemies and actors (kind, life, place, step) and the state line. Of the sound only
  whether anything is heard in the second before a mark, and what was dropped;
* where the names of keys put a letter of a message, which piece of the font page it shows and how wide it is, in any row: that is the test of the names
  themselves (`tests/test_options_live.py`); a word of an old sprite that happens to hold again exactly what the names once left there;
* of an option that changes play, what its test does not look at; where a test takes the run without the option as its measure, a fault both share;
* a connected controller's buttons and left stick (`hands` move only the right one), a player's desktop (the High resolution renderer's rows draw on the
  reserved graphics card and show on a hidden screen, every other row shows through SDL's dummy driver), device sound, changing an option during play, and any place of the game no route visits.

**The rules need no program.** Every row of `option_table.c` with `.built = 1` that holds a value has an entry, and no entry is for anything else (one with
`switch` may be for a row that is not built yet). `optionpairs.py` reads this from the table's source before it links or runs anything (`--rules`: only this,
the first step of `make pc-options-test`, before the build), and the first test of
`tests/test_optionpairs.py` does the same in the merge check, in well under a second: `option_checks.yaml: no entry for KEY, whose row in option_table.c is built: add ...`.
A row it cannot read for sure (no `.built`, two, another word than `1`, `0` or `PC_OPTION_LATER`, not the ids of `option_table.h` in their order) stops it.
A built row that the program greys has its entry too, and no row of the test. In the program without the High resolution renderer (no `VK=1`) that is
the Renderer's value `high` and with it Resolution, Steady models and Smooth edges: each is printed as not covered with the program's reason. The whole
set therefore runs with `VK=1` (after `make pc-vk-sdk`) in an MJS `--gpu` job: without a reserved card it is refused before the build, and a program
that cannot start the renderer, or greys it, stops the test (`--high`).

Tests: `tests/test_optionpairs.py` on made-up runs. The real game is not part of the merge check (its 20 minutes are for all tests together):
`make pc-options-test PLANTED=1` runs, in the real game, five wrong options (`tests/data/optionpairs_mutant.c`) that the tool has to find: one wrong alone, two pairs
that are right alone and wrong together, and Fix flicker writing a byte of the game's memory (`--mutant alone`, `together`, `play`, `memory`; the last on `ruin`, the
only route on which Fix flicker changes a picture: from cd:28+668 on, after GAME OVER); an entry that says the sight is seen on a route where no mouse aims; an entry that gives Mash text the test of Drops last longer on `drops`
(its drops last as ever, which the test has to say); a letter of a message one line lower with scheme 2.0 (`--mutant names`: a field the names of keys never
write), on `ruin`; and, with nothing planted,
the same rows over `look` and `ruin`, Drops last longer over `drops` and the scheme alone over `ruin`, which pass.

## FSR 1

`graphics.upscaler=fsr1` puts AMD's FidelityFX Super Resolution 1 over the finished picture, in place of `[display] filter`: EASU enlarges
it along its edges, RCAS sharpens the result (0.25 stops under the full strength, AMD's sample's default). Off by default.

* **Where it runs.** The SDL presenter uses up to eight CPU threads. The Vulkan presenter uses two fragment shaders on the
  scaled picture (1x through 8x). EASU writes a floating-point image and RCAS draws it into the window before overlays.
  Both dimensions must grow. Otherwise the usual Filter setting applies. For example, 4x at 960x720 skips FSR 1.
* **Code.** `src/pc/features/fsr1/fsr1.c` is the filter, a port of `ffx-fsr/ffx_fsr1.h` at a pinned commit (named there with AMD's MIT licence;
  `tools/pc/notices.py` copies that licence into the release's notices). `src/pc/sdl/fsr1_sdl.c` holds the threads and the texture. `pc_video_present`
  calls it once, after clearing the window and before anything drawn over the picture; when it draws nothing, the plain picture is drawn.
* **SDL output.** The texture has the size of the picture in the window (`[display] fit` decides it) and is drawn one pixel to one. A
  picture that comes again, as each of the game's 30 a second does, is not filtered again. A window no larger than the picture shows it plain.
* **Cost** of presenting one new picture with the software renderer, 8 threads on a shared EPYC 7702P server (MJS 261221-170250-c11e9b;
  one present each, off / on): 1440x1080 1.4 / 20.8 ms, 2880x2160 5.4 / 55.2 ms. A new picture comes every 33 ms at best, so 4K is too slow
  on such a processor.
* **When it cannot run.** Vulkan logs one warning per presenter, draws with Filter and retries after a resize.
  On SDL, without the memory or a texture of that size, the plain picture is shown, the option's row says `Not possible at this
  window size`, and the next change of size tries again.
* **With Smooth edges on** FSR 1 works on the shrunk picture ([smooth-edges.md](design-2.0/smooth-edges.md)).
* **Text and menus** already in the game picture pass through FSR 1. Window overlays are drawn afterward at window resolution.

Tests: `tests/test_fsr1.py` and `tests/test_pc_vkpresent.py`. The filter is compared with AMD's own shader text compiled as C++ (`tests/fsr1_reference.py` writes
`tests/data/fsr1_reference.txt`, and `tests/fsr1_scaled.py` uses that generator with a five-bit input for `tests/fsr1_scaled.txt`).
With the Vulkan SDK installed, measure 4x to 1920x1440 on the default driver with
`MML_FSR_COST=1 PYTEST_ADDOPTS="-s -k test_fsr_cost" make pc-vk-present-test`. The test uses the offscreen SDL driver.

## pc_game start-up

What the PS1's BIOS and crt0 do before the game's first function, done by C in `src/pc/game/pc_main.c` (M7 task 10). The program is
`pc_game [--cue FILE | --chd FILE] [--exe-sha1 HEX] [--frames N] [--ramhash FILE [--ramlines FILE] [--checkpoints N] [--margin N]]` (`--frames`: "Idle hook" below).
No arguments, or `--play` with options, loads user config and opens a window; see [Playing on Linux](playing.md).
The repository disc defaults below apply to developer invocations (flags without `--play`).

1. **The disc.** `--cue` or `--chd` (one only; default `<repository root>/disks/us/MML.cue`, or
   `<repository root>/disks/us/MEGAMAN_LEGENDS.chd` when that CUE is absent; the root baked in at build time (`PC_REPO_ROOT`), or, in the release program
   `build/pc/release/pc_game` that `make dist-linux` ships, the executable's folder found at start-up: no build path is baked in, m7-relpath1;
   [build from your own disc](building-from-your-disc.md)) is opened read-only through the CD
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
4. **The rest.** `pc_hooks_set_frame_limit` (with `--frames`), `pc_r4_install`, `pc_kernel_init`, `pc_clock_reset`, checkpoint 0 (with `--ramhash`), then `Game_run_frame_loop()`.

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
`include/pc_hooks.h`; the arguments are not evaluated on the PS1). The uses today are `PC_HOOK(checkpoint);` at the top of `Cd_request_finish` (`src/main/cd_loader.c`), after the
declarations (the compiler is C89), and `PC_HOOK(frame);` / `PC_HOOK(idle, Frame_vsync_count[0] < lim);` in `Game_run_frame_loop`'s frame loop (next section). `src/pc/runtime/hooks.c` defines `pc_hook_checkpoint()` (calls the handler `pc_hooks_set_checkpoint` installed, none
by default), so any program linking `libgame.a` resolves it. `make check` is byte-identical with the hook (the macro is empty there); that is the proof.

**`PC_HOOK(sound_request, cmd)`** (`Game_over_state` step 2, `src/main/game_states.c`): the sound request with the command alone. The original calls `func_8001A008` with the command in a0 and nothing else (a1/a2 are what `Cd_wait_idle`'s frames left), and a prototyped C call cannot be written. `PC_HOOK(...)` is empty on the PS1 and cannot stand in for the call, so the site is an `#ifdef VERSION_PC` / `#else` pair whose PC arm is only the hook; the PS1 arm is the call through an unprototyped function type, which keeps the original's instruction stream (`make check` and `diff.py` prove it). Chosen over a general `PC_HOOK_ELSE(name, ps1_stmt, ...)` form: there is one such site, and a statement-level macro that selects the PS1 statement would be a second, unrestricted way to write different game behavior per build (the objection to the earlier `PS1_OR_PC`, which is gone). `pc_hook_sound_request(cmd)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) makes the typed call `func_8001A008(cmd, 0, 0)`. `hooks.c` lives in `libpcrt.a`, which the programs without the game link too, so its reference to `func_8001A008` is weak (the hook is only called from game code, which defines it). Why 0 and 0, for this command: the consumer of command 0x41 (kind 1 in `Sound_command_records`, `Sound_command_start_sep`) reads the queued word +4 only for being nonzero (nonzero skips the shortcut for a slot already playing the command) and never the word +8, so the zeros take the ordinary path and nothing else is selected. Other callers do pass nonzero payloads for their own commands (`collide_moji_hud.c`: `(0x81, 1, 0)` at line 4646, `(0x84, 0, 0x64)` at line 4220); this is not a convention of the sound request. `src/pc/functest/Game_over_state.c` checks the queued record (byte 0 = 0, +2 = 0x41, words +4/+8 = 0) through the production `func_8001A008`.

**`PC_HOOK(marker_make, ...)`** (st19 `func_80106CF4`, two sites, `src/ovl/st19/near_actors_and_gun_foes.c`; acknowledged deviation, m7-headers10 r2): the PS1 code calls `Stg_particle_emitter_spawn_warmed` (`func_8010E99C`) (six parameters, `awards_and_effects.c`) with five arguments; the sixth, `flag` (bit 0x20 of the made object's byte +6 is set or cleared by it), is the callee's read of the caller's outgoing-argument word at sp+0x14, which `func_80106CF4` (frame 0x38, fifth argument at sp+0x10) never writes: old stack content, no constant value. Each site is an `#ifdef VERSION_PC` / `#else` pair like `sound_request`: the PS1 arm is the call through the five-parameter `MakeMarkerFn5` cast (the original's instruction stream), the PC arm is the hook alone. `pc_hook_marker_make(pos, a, b, n, w)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) makes the typed six-argument call through the R4 lookup (`PS1_FN`, address `ST19_MARKER_MAKE_FN` in `include/memmap.h`) with **flag 0**. The 0 is the project's native residue policy (`PS1_RESIDUE`), **not** a proven PS1 value: reproducing the PS1's stale byte would need runtime evidence or a modelled PS1 stack. Effect of the choice: the made marker object's bit 0x20 of byte +6 is cleared.

**`PC_HOOK(model_chain_no_head, head)`** (`Model_draw_entry_mode0`, `Model_draw_entry_mode2`, `Model_draw_entry_mode3`, two sites each, `src/main/world_draw.c`; m7-fablepass9): a chained face (flag bit 28) links right after the last head primitive, whose address the loop keeps in a word that starts as 1. The PS1 code has no test for a chained face that comes before any head face: it would link through address 1, or hand slot 1 to `Model_split_quad` (an address error the game's data never causes). The hook returns nonzero for that start value and the PC build skips the face's link or its split; the functests' head-one cases pin the skip. The PS1 build has no code at the two sites.

**`PC_HOOK(st06_ray_hit, ...)`** (st06 `func_801180F8`, two sites, `src/ovl/st06/flyers_and_routes.c`; m7-sweep100 r3): the PS1 code calls `func_80118708` with the stage record and the player record, but the callee takes the stage record alone and never reads the second argument (the other callers pass one). The unprototyped declaration (`()`, `include/ovl/st06_decls.h`) keeps the original two-argument call on the PS1 side (a prototype changed `func_801177D0` and `func_8011837C` and overflowed the payload: `docs/hard/hard-m7-sweep100.md`); the PC side, through the `RAY_HIT` macro (`#ifdef VERSION_PC`), makes the typed one-argument call: `pc_hook_st06_ray_hit(rec)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) through the R4 lookup (`ST06_RAY_HIT_FN` in `include/memmap.h`). No value is lost, so this is not a residue choice.

**`PC_HOOK(hit_queue, ...)`** (st03 `func_80111F98`, r2): `Hit_queue_test` takes four arguments, the PS1 caller passes three (`val` is a stale `a3`). PC arm: `pc_hook_hit_queue` passes val **0** (`PS1_RESIDUE` policy, not a PS1 value). Test `st03_func_80111F98.c`.

**`matrix_trans_zero`: measured** (M7 stage 6, task `mulwatch`; a one-off probe, not a repo tool). `PC_HOOK(matrix_trans_zero, &mul)` in st00 `func_80112D14` (`src/ovl/st00/stage_entry_and_intro_cues.c`) zeroes the three
translation words of the local `mul` that `MulMatrix0` leaves alone, so the copy to record+0x2C/0x30/0x34 stores a defined value on the PC (stack contents on the PS1). Question: does anything read those words?
Method: the boot smoke (`redux/boot_smoke.lua`, title, New Game menu, first stage, then 16,000 live frames with no input: 18,368 vsyncs from boot) in PCSX-Redux (`-interpreter`, BIOS SCPH-7001
(US), `Scph7001.bin`) with a passive Lua probe loaded through `MML_SMOKE_PROBE` (kept in the session scratchpad, not in the repository): an Exec breakpoint on `func_80112D14`'s entry (address from
`build/us/ovl/st00.elf`, counted only while the window word `0x80100000` is st00's `0x13`), and on each record seen (`a0`) one Read and one Write breakpoint over its bytes 0x2C..0x37; each access decoded
from the instruction at `pc` (load/store opcode and `rs + imm` inside the range), the last store to each word kept per record, the record's byte 9 (`f09`, what `func_80113010` dispatches on) read at each load. Controls:
Exec counts on the dispatcher `func_80113010` (4,731 entries, f09 0x00 x3,412, 0x01 x91, 0x02 x620, 0x03 x608) and the handlers; the stores of `func_80112D14` itself were seen 91 times per word, one per call.
Of the 4,781 watched accesses 3,005 had both `pc` and `pc - 4` as matching instructions (the later was taken); the 894 loads and 882 stores with only one candidate were all at `pc`, and the three load sites
below have equal counts, so the attribution holds. Result (a third run asked for 40,000 live frames died part-way with a Redux `Lua Breakpoint invoker threw an exception`, no final dump, its last interim dump has the same counts; the 12,000 and 16,000-frame runs finished clean, `end errors=0`): `func_80112D14` ran 91 times on 2 distinct records (vsyncs 6,167..6,345, 90 of them on one record), and the words were loaded from **three sites only, all in main's `Model_draw_placed`** (`+0x178`, `+0x17c`, `+0x180`: `lw` of block+0x18/0x1C/0x20 = record+0x2C/0x30/0x34, a 16-byte block copy
into the stack local at `sp+0x38..0x47`), once per word per drawn frame:

| site (per word) | loads | value read |
|---|---|---|
| `Model_draw_placed+0x178/0x17c/0x180` | 90 per word, record f09 = 1 | last store `func_80112D14+0xb8/0xc4/0xd0`: the `MulMatrix0` translation words (stack contents on the PS1) |
| same | 620 per word, record f09 = 2 | the same stores (`func_80112E80` and the library's `MulMatrix0` write none of the three words) |
| same | 184 per word, record f09 = 3 | last store `func_80112F70+0x40/0x44/0x48`: another writer's value |

No load from any other pc (no st00 handler, no `StgMove` reader, no library code, not `func_80112D14` itself), none of a value no one had stored. Static check of `Model_draw_placed`'s asm: `sp+0x3C/0x40/0x44` are only
stored (the copy), never loaded, and no pointer into that range is formed (the `sp`-based pointers are at 0x10, 0x20, 0x28, 0x2A, 0x2C with reads to 0x39, and 0x48/0x50), so the loaded words are dead; the C
`Model_draw_placed` (what the PC runs) has no such copy. Verdict: the hook's assumption holds in the form "no consumer depends on the words" (the earlier static survey missed the load, a dead block copy); the
comment in `text.c` ("Nothing reads them") is not literally true on the PS1 and should say that. Limits: one autonomous run of the first stage's opening, two records; a Read breakpoint matches an access
by its first address.

**Idle hook and frame bound** (M7 task 12). `Game_run_frame_loop`'s frame loop (`src/main/game.c`) starts every pass by waiting until the VSync callback has raised
`Frame_vsync_count` to `scratchpad[1]` (2 at boot: one pass per two vblanks): `do { PC_HOOK(idle, Frame_vsync_count[0] < lim); } while (Frame_vsync_count[0] < lim);`. Nothing in that loop is a
library call, so without the hook the wait reads the same word forever (`make pc-game` was `FAIL (no exit within 20 s: hang)`).
- **The callback** that raises the counter is `Frame_vsync_cb` (installed by `VSyncCallback` in `Game_system_init`, and again by the scheduler's restart path in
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
  branch back to it) finds this one spin only (the other hits are loops over a finite range or list); LOGO's `while (Logo_decode_busy != 0)` is not in `pc_game`. The other waits of
  the boot rung are library calls and the kernel yield: `CdSync` and `VSync` move the clock (the CD layer's waits), but `DrawSync` returns synchronously without moving time (the
  software GPU is not asynchronous), and `ChangeTh` switches coroutines without advancing the clock itself; a task that yields returns control to the frame loop, whose idle hook
  then spends the time. `make pc-game` currently stops earlier, at an address-translation abort from `Sound_reverb_preset_address` (`s32 *Sound_reverb_preset_address[]` in `src/main/cd_loader.c` holds a
  host pointer that `Sound_mixer_step` reads back as a PS1 address; a decomp-lane fix, not an idle-hook matter).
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

**Checkpoint 0 against Redux** [M] (the run now ends at `ps1: ps1_to_host: address 0x005c91f8 is not in PS1 RAM` in `Sound_mixer_step`, in pass 0 of the frame loop, before any `Cd_request_finish`: `Sound_reverb_preset_address` holds a truncated host pointer (pointer-bearing extern, task 7); the PC reaches 1 of 6 checkpoints). 296 of 512 pages are compared (excluded:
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
Before the word masks (ramexcl r1), `make pc-ramhash` reported these two pages as the difference (now narrowed to 33 lines: `0x80098700-0x8009873F` (1 line) and `0x800F0000-0x800F07FF` (32 lines)).
**Evidence for `0x800F0000`** [M] (ramline r1: a Redux write breakpoint over `0x800F0000-0x800F07FF` and Write breakpoints on the DMA channel base registers, reset to checkpoint 5;
single values only): the producer is **CD DMA (channel 3) pointed at `0x800F0000`, 954 times between frames 722 and 1170, issued from `pc=0x800151CC`**, code that exists at that address only
while LOGO.EXE runs (ROCK_NEO.EXE loads over it later); the breakpoint also saw 1,978 CPU stores into the range, the last from `pc=0x80015214` (next to the DMA issuer; the first from
`pc=0x801C0D88`, not looked at further), and the line hashes equal checkpoint 0's at all six checkpoints. So the producer is LOGO's sector reader and the range is its buffer left over
by `LoadExec`, which the PC never runs; that a later store restoring equal bytes is excluded is not shown. **Proposed exclusions (added as word masks by ramexcl r1, "Word masks" below)**: (1) `lo: 0x80098730, hi: 0x80098733, class: kernel, reason:
"crt0 stores the BIOS-supplied return address here before main (Redux 0xBFC03D60); the PC has no BIOS caller"`: needs word-granular exclusions in the comparer (it takes page ranges only today; the line
files make a 64-byte granularity possible, a word one needs the words); (2) `lo: 0x800F0000, hi: 0x800F07FF, class: loader-leftover` (a new class), `reason: "LOGO.EXE's CD sector buffer: CD DMA 3
into it 954 times before LoadExec, unchanged to checkpoint 5; the PC boots ROCK_NEO.EXE directly"`, conditional on nothing else owning it (a write after `main` to the range would be hidden:
the comparer would keep the page range `0x800F0800-0x800F0FFF`, which matches today). The same class would cover the 13 window ranges of LOGO's STR buffers at checkpoints 4 and 5 (5,122 lines,
`0x80108000-0x8018AFFF` in 13 pieces: `redux.lines.json` against checkpoint 0 gives them: every line equal to Redux's own checkpoint-0 line while the PC's is zero).

## Word masks

Proposal B of the user's ruling of 2026-10-05 (ramexcl r1). The Redux reference is unchanged and the probe clears no RAM: **both sides apply the same
word-granular mask list to a scratch copy of the 2 MiB before hashing** (pages and 64-byte lines), so ps1ram and Redux's RAM are never written. The list is the new
`words:` section of `config/pc_ram_excluded.yaml` (its header documents the keys: `lo`+`hi`, or `symbol` (+`words`), or `generate: psyq-only`; optional `stride`+`offsets`
(the masked word offsets in each record of a range), `keep` (the mask of bits that stay compared, default none), `when_window` (`0x14` or `0x13`: applies only at checkpoints
whose own window word is that loaded chunk id; each side tests its own word), `class`, a one-line `reason`).

**Classes** (the first five existed; a one-line definition each, also in the file header):
- `kernel`: the BIOS/kernel area, or a word the BIOS/crt0 start-up or the kernel's event table fills (the HLE keeps its own kernel block).
- `stack`: stack pages: native stacks (`pc_coro`) differ from the PS1's, and the PS1's hold return addresses.
- `pointer-extern`: a page or word holding a pointer-bearing extern or a kernel TCB record (host-sized slots).
- `sound-staging`: SPU/VAB staging the PC's sound stubs do not fill (the in-place rewrite of a VAB head by `SsVabOpenHeadSticky`; `when_window: 0x14`, stride 16, offsets 8 and 12 as measured).
- `host-value`: a word where the game stores a host-specific value (`VSync(1)`'s scanline counter: `D_800D9BCC`, `D_800D9BD0`).
- `loader-leftover`: LOGO.EXE's residue in Redux's RAM (its CD sector buffer `0x800F0000-0x800F07FF`, its STR buffers in the stage window at checkpoints 4 and 5) that the PC never had. **Guarded, by
  ownership and not by value**: the entry hides only residue nobody wrote. Redux's probe puts Write breakpoints over the guarded ranges at checkpoint 0 and records, per checkpoint, the guarded words a
  load has written since then (a word counts when a written byte overlaps the bits its run masks: a load that writes only the kept half of a word leaves the masked half residue); such a word is no longer
  leftover, so **neither side masks it** and it is compared as it is (`owned_words`, the `ramowned.txt` record). The PC keeps its zero guard on every word still masked: its masked bits must be zero
  and Redux's must equal its checkpoint-0 values; a word that violates this is counted (`guard_violations`) and makes the checkpoint a DIFF. So a load that restores the checkpoint-0 bytes, or one the PC
  misses, cannot hide behind a value check: the word is owned, compared, and differs when the PC lacks the copy; and an incorrect PC zero copy where Redux's load owned the range is a DIFF too.
  The two breakpoint controls (the stage window word's watch fired, and the small-OT watch saw DMA writes) keep the visibility honest; the watches cost nothing measurable (two runs 1 m 40.5 s with and without).
- `hle-state`: the Psy-Q library's own variables, which the PC never writes (no library code runs) or the HLE keeps differently (`Cd_result` and the generated set below).
- `documented-deviation`: a difference of an HLE that this document documents (the eight ordering-table first words `ClearOTag(R)` writes: "libgpu HLE").
- `timing`: a loop-pass word that hides a real, known one-pass difference of the PC's CD timing (`Cd_state_ticks`, `D_80098934`, `Moji_frame_counter`, `D_800C0CC4`, `D_800C0D54`; "Attribution", Timing). These
  hide a real difference until the timing question is settled; each reason says so.

**psyq-only generator.** `generate: psyq-only` is resolved by `tools/pc/ramhash_mask.py` by **address and span**, not by symbol name: the game's roots are the targets of the game objects' relocations,
each **symbol plus its effective addend** (ramexcl r3): the MIPS REL entries keep the addend in the instruction or data word, so the generator reads it from the object's section contents
(`rel_addends`): an `R_MIPS_32` is the word at the site, `R_MIPS_GPREL16` the sign-extended low 16 bits, an `R_MIPS_HI16`/`R_MIPS_LO16` pair `(high << 16) + sign-extended low` (each HI16 pairs with the next LO16 of the same
symbol in the table, as the ABI says; that pair is exact). A LO16 with no HI16 pending (several loads after one `lui`, or a base kept in a register) is **reused**: the table does not say which `lui` supplies its base, so the generator does not try to tell:
the candidates are the HI16 relocations of the same symbol *in the same object section* (a section holds every function, so a pairing across
a function boundary and a loop's back edge are covered); with one distinct high half for the symbol it is that one (exact); with several the reference reaches `symbol + (hi_k << 16) + lo` for **every**
high half `hi_k` of the symbol in the section (one target per `hi_k`: that set contains the true one whichever `lui` it was). No register is matched and no dataflow analysed: the load's base register does not say which `lui` supplied it (a copy or an `addu` can put another base there). The rule is conservative and complete, with no residual.
A `jal`/branch target (code) is 0. A reference then reaches the symbol's own span (the whole object is
reachable from its base) and the one byte its addend computes, also past the symbol's size or inside the neighbour of an unsized symbol. An addend that cannot be determined (an unpaired HI16, an undecoded relocation type,
a site outside the section's contents, a reused LO16 of a symbol with no HI16 in the section) reaches the **whole candidate data interval** (`main_DATA_START`..`main_BSS_END`, below the symbol too: the target may be negative), for a direct reference and for a data-table entry alike. A reference through a data section symbol (`.data`/`.sdata`/`.bss`: the link places it, the objects do not say where) is placed through the link map (`build/us/main.map`, m7-ramhashmask1): it reaches that object's own section span and the byte its addend computes, like a symbol's span. When the map does not place it (no map, a size other than the object's, two placements) it reaches
everything, so no candidate is masked, and one warning line on stderr says so. The current build has one such object, `memcard_save.c.o` (6 GPREL16 references into its 15 B `.sdata`, all placed), and no undetermined addend (0 of 21,942 relocations; of the 6,222 HI16/LO16 pairs all 6,222 are table pairs, 0 reused LO16 sites). The reached storage is every definition of every reached name, by address span (an unsized symbol is one byte, an alias or an
interior address reaches the object it sits in), followed through the data objects' relocations (a game-referenced table that holds the address of a library variable, plus the table entry's own addend, reaches that storage) to a
fixpoint; a site the generator cannot resolve exactly (an inexact or source-less one) is followed conservatively, that is the target is kept compared. The candidates are the sized, single-address, non-function, library-named,
non-heap data symbols between `main_DATA_START` and `main_BSS_END` whose span overlaps no reached storage; a word is masked only if every other symbol touching its bytes lies wholly inside the merged candidate spans (a word that
rounds into game storage stays compared). Words an explicit entry lists are subtracted. `.venv/bin/python tools/pc/ramhash_mask.py --psyq-only` prints the symbols and the word count, `--list` the resolved
entries. It is regenerated at every run from the build. Against r2 and r3 (addends ignored / the last high half paired): the same 363 symbols and 10,668 words, the same mask (120,112 words, SHA-1 unchanged); of the 21,942 relocations 1,185 carry a nonzero
addend (1,157 in game objects, 24 in library objects, 4 in data objects) and none lands in a selected variable. Against r1 (name-based): the one word that left is `0x800C0F94` (`D_800C0F68`, 46 bytes, ending mid-word,
`D_800C0F96` is game storage). Seven data relocations target candidates, all from sources no game code reaches.

**Consistency.** The resolved list is written as `build/pc/ramhash/rammask.txt` (`rammask 1`, `sha1`, `runs N words W`, one `run ADDR NWORDS KEEP WHEN GUARD` line each, `end`; the SHA-1 is of the run lines).
`redux_ramhash.py` passes it to the probe (`MML_RAMHASH_MASK`; `--mask FILE` or `--no-mask`) and records `mask` (`sha1`, `runs`, `words`, or null) in both JSON files. **What each file records**:
`redux.json` (the page file) has per checkpoint `masked`, `guard_violations`, `owned_words` and `owned` (the owned runs `[address, words]`), and `owned` (`sha1` of the ownership record, or null) at top
level; `redux.lines.json` (the line file) has per checkpoint `masked`, `guard_violations`, `owned_words` and the `owned` identity at top level, no owned runs. `redux_ramhash.py` also writes
`ramowned.txt` (`ramowned 1`, the mask's SHA-1, the SHA-1 of the cp lines, one `cp N <-|0xADDR:NWORDS,...>` line per checkpoint, `end`). `ramhash_run.py` hands the mask to `pc_game --rammask FILE` and the record to
`--ramowned FILE`; `pc_game` refuses a malformed file (misaligned, overlapping, outside the RAM, wrong counts or SHA-1, a record of another mask) and records the same fields in its page file (`masked`,
`guard_violations`, `owned_words`, top-level `owned`) and line file. A mask with a guarded run needs the record: without it the first checkpoint is refused, as is a checkpoint the record has no line for.
**The comparer requires the evidence**: a file hashed with a mask must carry `masked`, `guard_violations` and `owned_words` at every checkpoint (page and line files; the writers emit them in both: the Redux
runner copies the page log's counts of the same checkpoint into `redux.lines.json`, `pc_game` writes the same three numbers in both files), Redux's page file the owned runs at
every checkpoint when the mask has a guarded run, and both files (and both line files) the same `owned` identity; a missing field, a mismatch or a count of the wrong type is exit 2, and the legacy defaults apply only to an
unmasked file. Every checkpoint of a line file is held to the mask list and the ownership record (`masked` = words that apply at its page checkpoint's window word minus the owned, `owned_words` = the record's)
and to the same checkpoint of its page file (all three counts equal, so a nonzero `guard_violations` in a line file the page file does not have is exit 2), also at checkpoints beyond `--common`. It resolves the list itself, checks both files were hashed with its SHA-1, derives the expected `masked` (words that apply minus owned) and compares it per checkpoint and side.
The match line adds `words masked: class count, ...` and `leftover words a load owns, compared: N`.

**Result** [M] (`make pc-ramhash`, 6 of 6 checkpoints on both sides): differing lines before the masks 33/131/135/140/5332/5332 (unchanged since r1), after 0/0/0/0/0/0; every checkpoint MATCH (checkpoints 0-3: 296 pages compared, 216 excluded;
4-5: 480 compared, 32 excluded); guard violations 0; the two Redux runs identical. Words masked at checkpoints 4 and 5: loader-leftover 108,186, hle-state 11,380 (r1 11,381: the word `0x800C0F94`), sound-staging 524,
documented-deviation 8, kernel 7, timing 5, host-value 2 (checkpoints 0-3: loader-leftover 512, hle-state 11,380, documented-deviation 8, kernel 7, timing 5, host-value 2). **Owned words: 0 at every checkpoint.** The probe's Write
breakpoints saw two CPU writes (PC `0x8001C314`, in `Cd_state_read_chunks`'s range) to the two kept bytes of the word `0x8016734C` (the MDT chunk's last two bytes, the kept half of that entry): the masked half is still
residue, so the word stays masked and guarded (r1's value-based guard happened to pass for the same reason). No difference remains outside the masks; the `timing` entries do hide the one-pass difference of "Attribution".

Tests: `tests/test_ramhash_mask.py` (schema and field types, resolution, overlaps, symbols, the generator rule and its regressions, the mask text, the reference application, the guard, the ownership record), the Lua side in `tests/test_redux_ramhash.py`, the comparer in
`tests/test_ramhash_compare.py`, the writer in `pc_cdtest` (`exetest.c`, `test_ramhash_mask`) and `tests/test_pc_ramhash.py`. `tests/test_ramhash_scenario.py` composes the two ownership controls end to end (needs `make pc-test` for `pc_cdtest`): synthetic Redux and PC images, the Redux side hashed by the probe's own Lua `apply_mask` under LuaJIT with the written-bytes array the ownership record comes from, the PC side by the C writer through `pc_cdtest --ramhash-scenario MASK OWNED PAGES LINES WINDOW:IMAGE...` (loads the images into `ps1ram`, one checkpoint each), then `ramhash_compare.py` on the page and line files: a correct copy MATCHes with the owned words compared; a missed copy where Redux's load restored the checkpoint-0 bytes, and a wrong all-zero copy, are DIFFs; a PC run with another ownership record is exit 2; and the same images with the ownership handling disabled in memory (the Lua branch off, the comparer's record lookup off, the record emptied) no longer give those verdicts.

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

**Through Vulkan (developer switch).** `MML_VK_PRESENT=1` in a build made with `make pc-vk-game` replaces SDL's renderer by
`src/pc/sdl/video_vk.c` and `src/pc/gpu/vk/present.c` for the same picture, fits and filters; off, and in every ordinary build, the path here is
unchanged (`docs/design-2.0/renderer-plan.md`, "The presenter"). With `--renderer vulkan` the window takes the game's picture from the renderer's image at its scale: `docs/design-2.0/scale-play.md`; with `--smooth-edges` drawn twice as large and shrunk: `docs/design-2.0/smooth-edges.md`.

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
| `--window` | opens the window (resizable, first size `--scale` x 320x240, default 2; the picture letterboxed, nearest-neighbour scaling, so aspect and integer scaling are left to SDL's logical presentation), presents once per vblank, **paced to 60 presents a second** (it is a real-time view: the boot's CD time is paced too, so the first seconds are slow; a run that falls behind does not catch up in a burst). The keyboard and gamepads reach port 1 through `pad_sdl` (mapping in `pad_sdl.h`). Closing the window, SDL's quit event (also SIGINT/SIGTERM) or confirming Quit game ends the run: `pc_game: window closed`, exit 0. No device: `pc_game: setup error: the picture: --window: SDL_Init: ...`, exit 2. |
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
Escape as a menu request, a key reaching the pad core, the pacing lower bound, the refusals). `pc_padtest` also checks the clock observer (once per counted vblank,
in order, before the callback, not while vblank handling is off, nested vblanks included, kept across `pc_clock_reset`).

**What it shows today (2026-10-03, `make pc-game DUMP=...`, `--frames 6000`; `pc_game` then stops at `pc_missing_func: Title_draw_lower_quads`).** Vblank 100 and 300:
black, 256x240 (the boot's CD loads; the game has not set a display yet). Vblank 450: 320x240, the title demo's sky and sea, dark (fading in), a small
airship at the right edge. 600: the same, brighter, the first line of the opening text ("In a world covered by endless") rising from the bottom. 1000 to 4000: the
opening text scrolling by line (white, anti-aliased, over the sea and clouds, readable: "...Mother Lode...", "...Diggers..."), the airship drifting across.
6000: "Duty... Power... Who can say what truly motivates the Diggers?", a sea marker tower rising from the water. So textured, semi-transparent and
shaded primitives and the sky background render; no garbage and no gap is visible. The PRESS START screen and the New Game menu are later than the point
where `pc_game` stops (the Redux boot smoke's title is at its frame 1805, `make smoke`'s first-stage screenshots show the player in a dark room); the
pixel comparison with Redux at one game frame is task 17, not this one.

### Overlay layer

2.0's layer over the finished picture (m7-overlay20a; `docs/design-2.0/renderer.md`, option O): text, message windows, filled boxes, ring
segments and pictures at the window's own resolution, for the skip prompt, the play timer, the crosshair and the save messages. The Options
pages and the Skip prompt (pc-skip.md) use it; nothing draws by default. No game hook: it reads the game's font from the software VRAM and four tables of the game,
writes neither the game's memory nor the VRAM, and the dumps never hold it.

- **Layers of a picture** (`overlay_layers.c`, m7-optmenu20afix1): each feature has a fixed slot, from the bottom crosshair, play timer, Skip
  prompt, Options window. It gives its slot a function once, with `pc_overlay_layer_set`; `pc_overlay_compose` asks each for its list once a
  picture, and `on_vblank` in `frontend.c` hands the joined list to the presenter. That is the only place, so a new feature adds no line
  there (`overlay.h` shows what each slot's owner calls). The developer's test card has a slot too and replaces all others.
  - A picture holds 64 elements and 1,024 letters. If the layers want more, the upper ones keep theirs: the end of the lowest is left out,
    and the log says so once.
  - If no layer has anything, the presenter gets no list and works as without the overlay; the font is not even looked at.
- **Interface** (`src/pc/features/overlay/overlay.h`, no SDL type): a feature fills a `PcOverlay`, a fixed-size list. An item hangs from a
  corner (or the centre) of the shown picture; every length is a fraction of the picture's height, so nothing is stretched, also in the
  `stretch` fit. `pc_overlay_item_draw` turns an item into an RGBA bitmap; a presenter places and blends those bitmaps, and mixes a
  window's inside with the picture ("A window's inside" below), so another presenter needs its own version of
  `src/pc/sdl/overlay_sdl.c` and nothing else.
- **SDL presenter:** `pc_video_set_overlay` names the list; `pc_video_present` draws it between the game's texture and
  `SDL_RenderPresent`. Each item keeps a texture and is drawn again only when its look or the picture's height changes; moving it costs
  nothing. An empty list makes no SDL call and no allocation. An item that fails is left out with one message; the game goes on.
- **Font and window style** are the game's (user 2026-12-21), so the layer matches the game's message boxes. `pc_overlay_font_read` takes the
  letters from the font page at VRAM (960, 256) while the game runs, their steps from `Moji_glyph_advances`, the palette through
  `Moji_colour_cluts[0]` and the window's colours from `Moji_window_colours` and `Moji_window_gradients`. Nothing of it is in git or in the
  program: `overlay_font.c` holds only which text code shows which character. A feature calls it before it fills its list; it costs one
  comparison while nothing changed. Size `PC_OVERLAY_GAME_TEXT` is the game's own text size; letters are enlarged without smoothing.
- **A window's inside** is the game's operation, per channel, on whatever lies behind the window: B minus one colour, not below 0, then the
  mean of that and a second colour (m7-overlay20afix1). `pc_overlay_item_inside` gives the area and both colours; the presenter does the two
  steps there first, then blends the item's bitmap, which holds only the frame, over it.
  - A renderer with blend modes draws two flat quads: a reverse-subtract blend (destination minus source), then an ordinary blend at alpha
    128. It works in 8 bits and the game in 5, so a channel can end up to one 5-bit step higher. OpenGL takes the subtracting mode only when
    colour and alpha use the same operation.
  - SDL's software renderer has no such mode (`SDL_SetRenderDrawBlendMode` refuses it): the presenter reads back what is drawn there so
    far, mixes it with `pc_overlay_inside_mix` in the game's 5-bit arithmetic and draws the result. Over the game's own picture this is exact.
  - The Vulkan presenter (`src/pc/gpu/vk/present.c`) draws no overlay yet. It needs two pipelines for flat quads after the picture:
    `VK_BLEND_OP_REVERSE_SUBTRACT` with both colour factors `ONE` and `taken` as the colour, then `VK_BLEND_OP_ADD` with constant factors of a
    half and `added`; alpha keeps the destination's. Then the bitmaps, premultiplied (`ONE`, `ONE_MINUS_SRC_ALPHA`), all in list order and
    into a UNORM target (an sRGB one would blend other numbers).
- **Our own letters:** a character the page lacks, and every character until the game has loaded its page (or while something else lies
  there), gets a cell drawn from our own strokes in the same palette. No font file and no licence notice.
- **Test card:** `pc_game --window --overlay-test-card`. `tests/test_pc_overlay.py` checks its pixels at two window sizes in each fit
  mode, the work done by an empty layer, and equal RAM, VRAM and pictures over the first 700 vblanks of the boot with the card on and off.
  It also checks a window's inside over five backgrounds and every level of each channel, and each window of the running game (New Game to
  the first ruin) against ours over the same picture, with the software renderer and, given a Vulkan driver, with SDL's Vulkan one.

### Keyboard and mouse names

The [button picture study](design-2.0/glyphs.md) records the width limits and the choice of option B.
`features/key_names.c` adjusts the sprites emitted by Moji_run_windows before drawing. It uses
the same GPU selection path as the watched font, so both renderers see the same strips. Options
draws page controls as overlay text. The skip prompt and launcher already use text for keys.
Use `--glyphs off` for the original page. With the US extract and SDL built, run
`tests/test_pc_glyphs.py` with GLYPH_SHEET and KEY_ROWS set to private output paths to save
the font samples and the before and after sheets beside the row data. Keep those pictures local.

### Skip cutscene

In a file of its own: [pc-skip.md](pc-skip.md).

### Flicker capture

A developer option, off by default (m7-flickcap1; `docs/design-2.0/renderer.md`, "F. Flicker"; results: `docs/design-2.0/flicker.md`):
`pc_game --flicker-log FILE [--flicker-passes FIRST:LAST]`, FILE under `build/`. It says which patches of the picture changed and came back
within 8 passes, and why. `tools/pc/flicker_report.py FILE` sums a log up. Not together with `--dump-gpu-at` (both use the GPU's one tap).

- **What it watches** (`src/pc/features/flickcap/`): the GPU's input (tap and ordering-table sink), the last four painters of every pixel
  (`gpu_soft_set_history`), and the drawing code's reports: `PC_HOOK(draw_tile)`, `draw_source` and `draw_reject` in `world_draw.c`, `shadow.c`
  and `model_tables.c`, which name the object being drawn, its depth, and each face or object left out. It writes no game memory:
  `tests/test_pc_flickcap.py` compares the RAM hash at 13 checkpoints of a new game with the capture on and off.
- **`P` line, one per pass:** moment, vblank, the buffer shown and the one drawn into, the table walked and the pass that built it, counts of
  packets, primitives, `dropped_size`, clamped vertices, polygons torn by the drawing offset (`wrap_prims`), near rejects (objects, model
  faces), faces culled with a corner too near to project, tile lists cut short, model faces rejected as off screen though their box is on it,
  order changes, detail-level switches (and those that went back), pixels nothing painted, and flicker pixels by cause.
- **`timing` column:** `D` the shown buffer is the one drawn into, `W` it is not the one of the last picture, `S` no change of buffer, `T` the
  table walked is not the one the last pass built; `-` in step.
- **`F` line, one per patch of 24 pixels or more** that came back: the passes, pixels, cause, box, what was there and what stood there instead
  (`kind:id:command:texture box`; a tile's id is its cell, any other the record's PS1 address). The causes are listed in `flickcap.h`.
- **Limits:** a packet is named after the last source reported before it, so what an overlay draws with its own code carries the id of a map model or
  object before it. `moved` is motion, not flicker, and the report leaves it out, unless most of the picture is back after exactly one pass, pass after pass:
  then two pictures take turns, and the report names the span (`alternating`). A cause is that of the change in the drawing, not a judgement
  that it is a fault: blinking lights and an actor's invulnerability blink show up too (`shade`, `srcgone`). At most four layers a pixel are
  known, so `cover` can hide an order swap deeper down.

## Boot-rung RAM comparison

The equivalence test of the boot rung (D4', D-M7 in `docs/PLAN.md`; M7 study section H): the PC's 2 MiB of `ps1ram` at fixed moments
of the boot against Redux's at the same moments, page by page, exact inside a mask list. This section is the Redux side and the
comparer; the PC side (`PC_HOOK` in `Cd_request_finish`, `pc_game --ramhash FILE`) comes with the PC entry (M7 task 8). Tags: **[M]**
measured by the committed command. Hashes, addresses and counts only; a RAM dump never leaves Redux.

**Moments.** Checkpoint 0 is the first entry of `main` (`Game_run_frame_loop`, the first game function; the ELF has no symbol `main`) while gp is
ROCK_NEO's (LOGO.EXE has its own gp and code at the same addresses). Checkpoints 1..N are the entries of `Cd_request_finish` (a C function,
`src/main/cd_loader.c`: the CD request's completion), numbered from the program's start. The default run stops at the first one whose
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

**A known word-level difference: `D_80098678[3]`** (4 bytes at `0x80098684`). The scene camera step `Camera_scene_step` (`src/main/camera.c`)
aims the camera through `Camera_build_orbit_matrix`, which copies four words of its vector argument into `D_80098678[0..3]`. On the fade path the caller
builds the vector on its stack and writes three words; the PS1 leaves the fourth unwritten, so `D_80098678[3]` receives whatever that stack word
held, while the PC's C writes 0 there (`vec[3] = 0`, a four-word local: an out-of-bounds read is not an option). If the comparison shows this
word differing, establish its last writer first (a write watchpoint on the word in Redux, or the PC's own trace): only a difference whose last
write came from the fade path's call can be this stack padding; a difference from any other writer is not explained by it and is a bug to chase. The
rule: no page is excluded for it; an exception, if one is ever needed, is one word defined by its last writer (a difference counts only when the
last write to the word came from the fade path's call), and the non-fade call of
`Camera_build_orbit_matrix` (its vector is the camera block's own words at +0x48, all written) keeps the word compared.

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
`0x801D8000`, are the mode-0 primitive-buffer bases of `docs/pc-ordering.md`, "Game ordering tables and primitive buffers", so a missing write there is a graphics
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
the page files). Page exclusions stay page-granular; word-level ones are the `words:` masks ("Word masks" below).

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
  `D_8009AE30` (written by a kernel routine at `0x1440`, called from `SetPatchPad`), the event handles `Card_sw_event_ioe..18` and `Debug_exception_event_handle`): the handle values differ (Redux: the game's own
  first event, opened first by `func_80012938`, is `0xF1000005` and the first memory-card event `0xF1000000`; the PC's lowest-free table gives `0xF1000000` and `0xF1000001`); the
  BIOS's allocation order is not established (not modelled: `libkernel.c` marks it [A]) and the game only passes the values back. `0x80098730` is crt0's saved BIOS return address.
- **Library-internal state** (about 70 lines at cp1; class not in H.2, proposed `library-state`): words the Psy-Q library keeps in its own `.data`/`.bss` (SPU/SS init
  (`D_80090464...`, `D_800A33E0...`), the CD command queue (`D_80091B48`), the GPU command queue (`D_80097720...`), the pad patch table, `SsSetTableSize`'s tables `Sound_seq_table_buffer...`); the PC has no library
  code, so none of it is ever written (the writer is a library function in every case, found by the Redux trace; no library code was read).
- **Documented HLE deviations**: the 8 ordering-table first words (`D_800C0C74`, `D_800C0D04`, `D_800A4F50`...) written by `ClearOTag(R)`: the original links the last entry to a 5-word terminator
  at `D_800977D4`, the HLE to the table's end ("libgpu HLE"); at cp3+ the in-place rewrite of the VAB heads by `SsVabOpenHeadSticky` (146 words in each of the two heads at
  `0x8014B000-0x8014B83F` and `0x8014F840-0x8015007F`: word 2 of every 16-byte record of the table, 128 words, and word 3 of 18 of them: Redux holds small counters `0, 1, 2, 3...` where the head
  has `0xFFFFFFFF`; the PC's stub leaves the head untouched, "libsnd/libspu stubs").
- **Host values**: `D_800D9BCC`/`D_800D9BD0`, `VSync(1)` (the scanline counter: the game stores it every frame; PC `0xDEF0`, Redux `0xBB03` at cp1).
- **Timing** (m7-timing r1; scratch tracer, nothing kept; every figure below is a Redux (BIOS not recorded, probably SCPH-7001), `-interpreter` measurement): from cp2 on the loop-pass counters and the buffer parity differ: `Cd_state_ticks` (the CD-ready callback's counter),
  `D_80098934`/`D_800C0CC4`/`D_800C0D54` (the double-buffer base and the two list heads), `Moji_frame_counter` (`0x1C` against `0x1B`: one pass), because the PC reaches each
  `Cd_request_finish` one loop pass later than Redux (cp2: Redux pass 42, PC 43; cp3 131/132; cp4 174/175; cp5 185/186; cp6 194/195; cp1 is pass 14 on both). Common time base:
  Redux CPU cycles / 3763.2 = model ticks, Redux vblanks counted from `main`'s entry, the pass counted at the loop top (`0x80011ce8`, the `PC_HOOK(frame)` point) against
  `pc_cd_now`, `pc_clock_vblanks` and the hook's count. The labels agree for the whole of request 1 (enqueue pass 1, ReadN pass 3, first sector 4, last 13, finish 14, on both).
  **The measured CD event latencies agree** (this is all the agreement claimed): ReadN to first sector 122-123 ticks on Redux against the model's 122 = `2 * PC_CD_ACK_TICKS +
  PC_CD_READ_FIRST_PERIODS * PC_CD_SECTOR_TICKS_2X` (the first response, then 2 sector periods, for the Setloc + ReadN call), the reposition 1800 ticks = `PC_CD_REPOSITION_PERIODS` 30
  periods, a sector 60 ticks, sector counts and Setloc LBAs identical for all six requests. The finish is a different matter and does **not** agree: request 2's ReadN-to-finish is
  8098.6 ticks on Redux (`8099.5 - 0.9`) against 8400 on the PC, 301.4 ticks (two vblanks) apart. That interval is the game's own finish scheduling (the frame-driven loader's
  state machine, `Cd_state_read_chunks` state 3 then 4), not the drive's response, and it is the difference under investigation. The 0-1 frame gap (35 against 183) is Redux's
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
  or a replay is a hypothesis to measure, not a known fix. The writers `Cd_ready_cb_ring`, `Game_run_frame_loop`, `Moji_run_windows` are plain game code doing what the data says.

**The same lag in the Jev cross-check** (m7-jevdiv r1; every figure from `replay build/pc/jev/dry-default-xc12k/script.txt` on both backends). The first behaviour difference the Jev player found (pass 5205, the first `stun`: the knock-back yaw
3704 on Redux, 3960 on the PC) is not a bug in the hit code. `Player_hit_react` (`src/main/actor_actions.c`) turns the player by `rand() & 0x100` - 0x80, so the hit is -128 or +128 by one draw. The `rand()` results are the same sequence on both
backends (the 2,196 draws up to the hit are equal, value by value), but the two consume it differently: from the stage's first actor update on, Redux draws 14 numbers a pass (the per-frame wrappers `func_8010226C`, `func_801062EC`,
`func_80104864` each draw once per actor) one pass earlier than the PC, so at the hit Redux is at draw 2,181 (5178, bit 0x100 clear: -128) and the PC at 2,167 (8522, bit set: +128). The cause is the lag above, once more: the 14th
`Cd_request_finish` (the stage's data) comes at pass 4482 on Redux and 4483 on the PC (`cd` 14 and the Game_work state byte 3 appear one state line earlier on Redux; every line of passes 4460-4492 is equal otherwise), and the actors'
updates start one pass later. Nothing shows in the player's state until a draw matters. **Proof:** a scratch patch (not kept) that skips 14 draws at the PC's first actor update makes the strict `replay --compare` of the script against Redux `SAME to pass 5230` over that window (71 state lines, step 1; unpatched, the same window agrees only to pass 5204). In the long patched run (whole script, step 6) x/y/z/yaw/hp/gmode/stun/lock/fire then agree from pass 4500 to ~6480, through the fight and the death at pass ~6000 and the game-over screen, but
that is field agreement, not a strict `SAME`: `cd` still differs at three sampled passes (4776, 4848, 4950: a finish a pass later on the PC), `txt` differs at 58 sampled passes between 4500 and 6480 (first at 4560, PC 1388595 vs Redux 1388596: the text-position lag of the cross-check section in `docs/emulator.md`), and the finish transition itself
differs before 4500. The evidence points to no correction in the hit code or the random generator; the discrepancy that remains open is the timing model (the finish lag above), whose cause is still undetermined. The remedies the timing paragraph lists (a per-pass CPU constant, a replay
of Redux's pass timing, comparing at state-based moments) are possible experiments, not known fixes: this experiment moves the random state, not either timing model, so it cannot say which one would remove the 14-draw offset. A second, independent difference follows in the same replay: after the death the game-over scene (`Game_over_state`, main state 9) steps on from its step 4 when the pad word
has bit 8 or `Sound_seq_slot_is_playing(0)` (`SsIsEos` of the jingle) answers 0; Redux steps on at pass 6481 (the script has no START there, so the jingle's end), the PC's sequence "never reaches its end by itself" (`SsIsEos` stays 1, "libsnd/libspu stubs", retired by the sequencer D9), so the PC
waits at step 4 for START. Both are one-pass or sound-model limits, not game-code bugs.

**Cause of request 14's lag (m7-cdlag1 r1, 2026-11-11):** the CPU time of the chunk loader's own work, not the drive. Request 14 is a `Cd_state_read_chunks` load whose
state 3 empties the sector ring each pass (`while (Cd_ring_flags[slot] == 1)`). The sectors arrive at the same intervals and in the same counts on both backends.
In pass 4480 Redux spends about 7 ticks on the byte-wise copy of a type-0 record's last 1,515 bytes, and the end-marker sector's interrupt (vblank + 16.1 ticks,
7.3 after `Cd_supervise` began) lands during it, so the loop takes the marker in that pass. On the PC the copy takes no model time and the marker (vblank + 4,
3 ticks after `Cd_supervise`) waits a pass. A scratch charge of 17.9 cycles a byte for that loop (reverted) moves finish 14 alone to Redux's pass and makes the
player fields agree to the death (pass ~6480) with nothing else of the jevdiv replay or `make pc-ramhash` (6 of 6) getting worse. The charge needs a `PC_HOOK` in
`Cd_state_read_chunks`'s PC body: game code, outside `src/pc/`. Figures and the four differences left are in `docs/emulator.md`, "Why the PC finishes request 14 a pass late".
Finish 15 (pass 4549 on Redux, 4550 on the PC) is late for a different, known reason: it is a `Cd_state_read_range` XA read (Setmode, Setfilter, Setloc,
ReadS and the finish in one Redux pass), and the PC's first ReadS response carries the Seek bit, the kept psx-spx deviation of "Same-moment frames" (the door
scene). Finishes 16-20 (m7-cdlag2 r1): XA reads 16-19 are late by the same Seek bit, and the lag grows by one a clip (the text command
`Moji_cmd_8F_cd_load` tests the same status byte, so it enqueues the next clip a pass later each time); 20 (a Pause the text issues) inherits +5. In scratch,
the byte charge, the Seek bit dropped and the thread time of `func_80012C80` in passes 4119/4120 (charged as Redux spends it) give every finish 1-15 and
every jev field from pass 142 to 6480 equal to Redux. Figures, the per-finish table and what a timing model needs: `docs/emulator.md`, "Why finishes 15-20 are late".

Next (user's call, with the timing paragraph's options as possible experiments): until the finish lag is understood and modelled, the measured agreement of the default-preamble script is the unpatched window 5160-5230 to pass 5204 and, with the scratch draw skip, the strict `SAME` over 5160-5230 plus field agreement in x/y/z/yaw/hp/gmode/stun/lock/fire to pass ~6480 with the `txt` and `cd` differences above; whether a per-pass CPU constant or a Redux pass replay would give a longer strict agreement is untested. The sequencer (D9) would end the game-over jingle. A press script that gives START in the GAME OVER screen avoids the second difference.

**The CPU-time switch: `pc_game --cd-timing cpu` (m7-cdlag3 r1, m7-cdlag4 r1; the default since 2026-11-11, the user's decision, m7-cdflip1:
"The default since 2026-11-11" below).** Behind one switch, `--cd-timing off|cpu`
(default `cpu` since 2026-11-11; `off`, the behaviour above, was the default until then and stays for comparisons; `jev_play.py --cd-timing`, `frame_run.py --cd-timing`, `ramhash_run.py --cd-timing` pass it on), the PC clock charges
game CPU time as m7-cdlag1/cdlag2/cdlag4 measured it on Redux (`-interpreter`, one constant each in `src/pc/runtime/cpu_time.h`, in tenths of a cycle, carried to whole
model ticks of 3,763.2 cycles): `PC_HOOK(cpu_threads)` after `func_80012C80` in the main loop, 0.7 ticks a pass (the quiet-pass thread time),
`PC_HOOK(cpu_copy_byte)` in `Cd_state_read_chunks`'s three byte-copy loops, 17.9 cycles a byte, and (cdlag4) `PC_HOOK(cpu_clear_word)` in `Memory_range_zero`'s word
clear, 7 cycles a word, and (m7-inphase2) at `PC_HOOK(cpu_threads)` 684 cycles for each GTE RTPT run since the previous pass (`pc_gte_rtpt_count`,
below), and (m7-inphase4) in `Cd_state_read_chunks`'s ring loop `PC_HOOK(cpu_sector_copy)` after each whole sector `func_800176DC` copies (3,725
cycles) and `PC_HOOK(cpu_vab_body)` after each sector of a sound bank's body sent to the SPU (6,638 cycles; "Main Gate's pass 5088, closed"
below), and (m7-inphase6) `VSync(1)` 65 cycles instead of its whole tick, with the loop head's library calls at their Redux cost (`DrawSync`,
`ResetGraph(1)`, `PutDispEnv`, `PutDrawEnv`, `DrawOTag`, `ClearOTagR`; "VSync(1) and the loop head's library calls" below); the same switch hides the drive's Seek bit (`pc_cd_set_seek_bit(0)`,
`src/pc/cd/cd_drive.h`: Read from a read's first response, as Redux shows it, cdlag2's variant). The hooks are PC-only (`PC_HOOK`; the three functions are
`INCLUDE_ASM` on the PS1 side). Measured off against on (same cards and presses; Redux references as named; "cdlag3" is the switch with the first two charges,
"cdlag4" adds the clear):

| item | off | on, cdlag3 | on, cdlag4 |
|---|---|---|---|
| CD finishes, cdlag2's 1,227-press script (Redux: 14, 42, 131, ... 5114, then 6027, 6096, 6137) | 1-21 each 1-5 passes late; 22-24 at 6551/6609/6612 | 1-9 and 13-21 equal; 10-12 one pass early (4227/4251/4256 against 4228/4252/4257); 22-24 at 6143/6201/6204 | **1-24 equal** |
| strict cross-check (`jev_play.py replay --compare`, every field of the state line) against Redux 4100-4400 (step 1: every pass compared) and 4400-12000 (step 2: cdlag3's `rx12k.log` samples the even passes 4400, 4402, ..., so a first difference from 4400 on is the first *sampled* one and the odd passes are not observed) | differs from 4120 (the New Game start a pass late); from 4400 on: `rand_calls` 4400, cd 4482, txt 4550 | differs from 4228 (finish 10 a pass early); from 4400 on: `rand_calls` 4402, x/z/yaw 5334-5336, hp 5430, cd 6028, txt 6138 | **SAME 4100-4400** (301 passes, every pass) **and at the 1,041 sampled even passes 4400-6480** (the 1,040 odd passes between are unobserved); first sampled difference 6482: Redux leaves GAME OVER at 6480 (cd 25), the PC stays there (the jingle end, "The same lag in the Jev cross-check" above), so the death at 6026 with hp -2 is Redux's |
| save seals (`pc_play_savepoint.press` from `sp4-before.mcd`, `pc_play_savepoint_load.press` from `sp4p.mcd`, each against Redux's card) | 112 bytes differ (each save) | byte-identical (both saves) | byte-identical (both saves) |
| stage-picture lag, 84 moments of 28 stage cards (stagepic1's cd lag: the PC pass of each moment's `cd:N+K` minus Redux's) | stage 5: 4/14/14 passes, stage 18: 2/2/2 | 74 moments 0, 9 at -1 (stages 0, 6, 28), 1 at +2 (stage 29) | **80 at 0**, 3 at -1 (stage 6), 1 at +2 (stage 29, +5,000: after the game over, as before) |
| P4 (closed-loop script in step with Redux, every field) | to pass 4119 | to pass 4227 | **to pass 6480** |
| `make pc-frame` | 13 moments, 6 match, 7 acknowledged | 4 match, 7 acknowledged, 2 unexpected (load-black, load-last-agree: finish 11 a pass early) | 7 match, 4 acknowledged, 2 unexpected: load-black, load-last-agree and load-first-slip MATCH (load-first-slip's timing ack is no longer needed); the display buffer now agrees at door-pre/a/b/end, so door-a and door-b are compared at the same moment instead of against each other (155 / 438 px, not attributed) and door-pre/door-end keep 70 / 52 px with their state words agreeing |
| P9's input-phase edge (p9drift1's tree-actual route) | UP reaches game logic in pass 6346 (Redux 6347) | the same: 6346 (all 11 finishes of the route Redux's) | the same: 6346 (the 11 finishes unchanged) |
| `make pc-ramhash` | PASS 6 of 6 | PASS 6 of 6 | PASS 6 of 6 |

**The cdlag4 model: what the thread time depends on** (m7-cdlag4 r1; scratch Redux Lua over the same script to pass 7000, nothing kept: `func_80012C80`'s
cycles per pass, each thread slot's `ChangeTh` span, the primitive bytes queued (`SCRATCHPAD(0x70)`), the `rand()` draws, the Main state, an instruction
histogram of chosen passes and every call of the word clears). The thread time is 0.4-57 ticks in the title and menu, 0.4-135 around New Game, 0-150 (median
116) in play, plus one 2,098-tick pass (4253, the stage's map set-up, `Stage_idx_hed_init` and `Light_bake_item_faces`). An **oracle replay** that charged
Redux's own per-pass thread time (scratch, reverted) put finishes 1-24 on Redux's passes; charging it only in passes 4100-4130 did the same, and charging it
everywhere but 4119/4120 (28.1 and 12.4 ticks) left 10-12 a pass early, while the play-phase time and the 2,098-tick pass moved no finish. Passes 4119/4120
queue no primitive and draw no `rand()`: 77% and 92% of their instructions are `Memory_range_zero` clearing 11,626 and 6,144 words (the New Game start), and
every one of the 72 calls in the 7,000 passes costs exactly 7 cycles a word (78,452 words, 549,164 cycles; all inside the thread pass; `Memory_range_clear`'s fill
is never called). **Predictor:** words cleared, 7 cycles each, on top of the 0.7-tick base. Its error: 22.3 against 28.1 ticks in 4119, 12.1 against 12.4
in 4120; over all passes the base-plus-clear model is as far off as the base alone outside the clears (median error 37 ticks, 116 in play), since play's
work is not a clear. A fitted play term was tried (primitive bytes and `rand()` draws: 15.2 cycles a byte, 24,065 cycles a draw, base -8,788, so median error
16 ticks, play 6, worst 65); in the oracle replay it changed no finish, so it is not kept (two fitted coefficients, one a proxy for actor work, and a
second hook before `func_80012C80`).

**Cost of flipping the default** (cdlag4): nothing for a player (the window is paced by the audio sink; the switch moves virtual time inside a pass).
One line in `pc_main.c` (the option's default). `make pc-frame`: drop load-first-slip's timing acknowledgement (now MATCH) and rewrite four: door-pre and
door-end lose their state words (buf/db/sy agree), door-a and door-b become same-moment comparisons whose 155 / 438 px have no attribution yet (a renderer
split like stagepic1's is needed before they can be acknowledged). `make pc-ramhash`, `make pc-vram`, `make pc-test`, the functests and `pc_cdtest`: none
(the setting is `pc_game`'s; the functests keep the hooks off). Documentation figures measured with the switch off (the Jev cross-check windows above,
stagepic1's lags, p9drift1's off figures) would be stale. Whether the PC clock should charge CPU time is the user's decision.

**The input-phase edge and ahead1's A2/A4 with the switch on** (m7-inphase1 r1; no code change: the switch is cdlag4's; scratch Redux Lua over the
main loop (`0x80011CE8` top, `0x80011D04` wake after the vsync wait, `Pads_update`, `func_80012C80` entry/return, the closing `DrawSync(0)`, the
loop end, the libcd calls and `Cd_ready_cb_ring`), gdb on `pc_game` for the same points, nothing kept; Redux `-interpreter`, SCPH-7001 (US)).
- **A2** (ahead1's four story cards, the six Continue presses, `Game_work` read at every loop top 1-5300 against ahead1's Redux watch): off,
  every card first differs at pass 82 (the sound slot, the CD lag above). On: Cardon and Lake are equal at all 5,300 passes, every CD finish on
  Redux's pass; Main Gate differs at one pass only (5088, `Game_work` +0x1DA..+0x1DE, a sound slot written a pass apart; not attributed);
  Clozer's finish 11 comes at pass 5065 on the PC against 5066 on Redux and `Game_work` differs from 5067.
- **A4** (Redux's own press script of each walk replayed on the PC, every observed state line from 5300 against Redux's): on, Cardon (802 of
  802) and Lake (974 of 974) are **equal in every field including `rand_calls`** (off: Cardon `txt` 7556, Lake x 8078, `rand_calls` from
  5300/5312). Clozer keeps its pass-8156 split (x/z/yaw 813/9868/292 against 786/9894/220); `rand_calls` first differs at 5354 (off 5318).
- **Clozer's finish 11: the vblank period.** The read is ReadN at pass 4975 to the last sector and `Pause` in 5064/5065, 415 sectors on
  both sides; the first-sector latency (122.9 / 122 ticks) and the 60-tick sector period agree. The last sector comes 10.9 ticks after
  `Pads_update` of pass 5064 on Redux, after that pass's end (its work, `Pads_update` to the loop end, is 9.2 ticks), so the finish falls in
  5066; on the PC it comes 3 ticks after, before the next top, so the finish falls in 5065. Most of the 7.9-tick difference is the vblank
  period: Redux's vblank is **564,398 cycles = 149.978 ticks** (measured over 605 frames here and 3,795 on the tree route; the 564,404 of
  "Timing" above agrees), the PC's 150, so over the 178 vblanks of this read the PC's passes run 3.9 ticks late against its sectors; the
  rest is ReadN's issue time (3.0 ticks after `Pads_update` on Redux, 1.0 on the PC) and the latency's 0.9. A scratch build (reverted) with
  a 149.978-tick vblank under the switch put Clozer's finishes 1-11 and all 5,300 `Game_work` passes on Redux's and moved its first
  `rand_calls` difference to 8312; it left cdlag2's script unchanged (finishes 1-24 and all 12,000 state lines identical to cdlag4's run),
  Cardon, Lake and Main Gate unchanged, the 8156 split and P9 unmoved. **Not landed:** psx-spx gives 263-line NTSC as 59.826 Hz (150.43
  ticks), and "Clock and pad" takes 60 Hz (150); Redux's 60.009 Hz contradicts psx-spx, so following Redux here is a fidelity decision
  for the user (the gpu-fidelity rule: a Redux/psx-spx contradiction is an acknowledged deviation). Size if chosen: S, about 15 lines
  (a carried fraction in `clock.c`'s boundary step, the constant in `cpu_time.h`, the switch's tests), plus re-measuring this table.
  **Acknowledged deviation** (the user, 2026-11-11 11:25): the vblank stays 150 ticks and Clozer's one-pass-early finish 11 is acknowledged until a
  real-console measurement exists ("The default since 2026-11-11" below).
- **P9 and Clozer's 8156: passes longer than two vblanks.** The loop waits at its top until `Frame_vsync_count` reaches `scratchpad[1]`
  (2 in all passes measured), then reads the pad. A press set at the top of pass N reaches the pad at the next vsync; it is read in pass N
  only when that top waits for a vsync. On the tree route (Redux passes 5000-6870) 339 of 1,870 tops do not wait: the pass before ran
  259-2,424 ticks of work from its wake (every top that waits follows at most 294), almost all `func_80012C80` (the threads; the closing
  `DrawSync(0)` waits 0-5 ticks, the rest of the pass 4.4 on average, at most 18). Of the 58
  pad edges, the 48 Redux takes in the PC's pass include 47 that waited; **all 10 it takes a pass later (6346 UP, 6364, 6478, ... 6508) follow
  a pass of 312-337 ticks**; the PC charges 0.7 ticks (plus clears and copies), so its top always waits and the press is read at once. An
  oracle (scratch, reverted: Redux's per-pass wake-to-end time charged at `PC_HOOK(cpu_threads)` for passes 5000-6870) put 57 of 58 edges
  on Redux's passes (the one left: the consumed mask goes 0 to 512 at Redux pass 6502 and at PC pass 6503, the PC a pass late). Clozer's walk: 26 of 200 Redux tops (8000-8200) do not wait, and
  the first input edge that differs is 8150 (pass 8149: 303 ticks), six passes before the 8156 observation. Moving the press to the next
  vsync on the PC would not help (the PC's top always waits); the thread time of play passes is what decides, and cdlag4's predictors miss
  it by a median 16-37 ticks against a threshold near 260-295 ticks that the 10 passes before the late edges (312-337) cross by 18-43. **Proposal** (not narrow, not landed): a play-phase
  thread-time model good to a few ticks near 300: per-actor-handler cycle costs measured on Redux and charged at the dispatch
  (`PC_HOOK` in the thread/actor dispatchers, a table per handler and per state), validated by the oracle's 57/58 and by A4; L, 2-4 days,
  300-600 lines with the Redux measurement tooling and tests. Until then an input-driven comparison (Jev, P9, ahead1's walks) agrees only
  where no pressed pass follows a pass longer than two vblanks.

| item (switch on unless named) | cdlag4 = this task (no code change) | scratch: + 149.978-tick vblank (not landed) |
|---|---|---|
| A2 `Game_work` 1-5300 (off: all four cards from pass 82) | Cardon, Lake equal; Main Gate 1 pass (5088); Clozer from 5067 (finish 11 a pass early) | Cardon, Lake, Clozer equal; Main Gate 1 pass (5088) |
| A4 Redux script on the PC, every state line from 5300 | Cardon 802/802, Lake 974/974 equal; Clozer x/z/yaw 8156, rand 5354 | the same; Clozer rand 8312 |
| P9 tree-actual input edges (Redux 58) | 48 on Redux's pass, 10 a pass early (6346 first) | the same |
| cdlag2's script, finishes 1-24 and the 12,000 state lines | 1-24 equal (the cdlag4 rows above stand) | identical to cdlag4's run |

**The threads' RTPT charge: play passes over two vblanks** (m7-inphase2 r1; scratch Redux Lua over the tree-actual route 5000-6870, the Clozer walk
5000-8300 and P4's first fight 4400-6600, `func_80012C80`'s cycles per pass and the main-loop points above, gdb and a reverted stats patch on `pc_game`
for the PC's GTE commands, primitives and calls per pass; nothing kept). Redux's thread time in a play pass is close to linear in the number of GTE RTPT
commands the PC runs in that pass (on all three routes every RTPT runs inside `func_80012C80`): over the tree route R² 0.982, median error 4.4 ticks;
NCLIP, RTPS, MVMVA, primitive and call counts add little near the threshold. Fitted through the 0.7-tick base the cost per RTPT is 683.7 cycles on the tree
route, 719.6 in the fight, 707.0 on the Clozer walk (pooled about 698); it stands for the whole polygon path (transform, NCLIP, OT insert, primitive), not
the command. **Landed:** `PC_CPU_RTPT_DECICYCLES` = 684 cycles in `src/pc/runtime/cpu_time.h`, charged by `pc_hook_cpu_threads` through
`pc_cpu_time_charge_n` on the RTPT count since the previous pass (`pc_gte_rtpt_count`, `src/pc/gte/gte_state.h`; read while the switch is off too, so
switching it on charges no backlog). **Classifier:** a pass is long when the next loop top does not wait for its vsync. Confusion over the 7,367
tops of the three routes (rows Redux, columns PC; wait / long):

| cost per RTPT | Redux waits: PC waits / PC long | Redux long: PC waits / PC long | tree-route edges on Redux's pass (of 58) |
|---|---|---|---|
| 0 (cdlag4) | 6,936 / 0 | 431 / 0 | 48 |
| 650 cycles | 6,907 / 29 | 27 / 404 | 57 |
| **684 (landed)** | **6,875 / 61** | **10 / 421** | **57** |
| 698 (pooled fit) | 6,818 / 118 | 3 / 428 | 56 (6574/6575 a pass late) |

At 684 the tree route is 1,486 / 44, 2 / 337, the fight 2,199 / 0, 0 / 0 (no long pass on either side) and the Clozer walk 3,190 / 17, 8 / 84. The false
long passes are near the deadline (Redux about 270 ticks of thread time against about 279 predicted): Redux's effective deadline itself moves (tops
that do not wait follow 259+ ticks from the wake, tops that wait up to 294), most likely the vblank interrupt's latency, which the PC does not model.
The 2,421-tick stage set-up pass (5087, no RTPT) is not modelled and moves no edge. Measured with the switch on (cards, presses and Redux references as in
the tables above):

| item | cdlag4 (inphase1's column) | + RTPT charge (inphase2) |
|---|---|---|
| P9 tree-actual input edges (Redux 58) | 48 on Redux's pass, 10 a pass early (6346 UP first) | **57**: all 10 on Redux's pass (UP in 6347 = Redux); one other edge goes a pass late, the consumed mask 0 to 512 in 6503 against Redux's 6502 (the one the oracle left) |
| Clozer walk input edges 8000-8200 (Redux 3) | 2 (8150 a pass early) | **3** |
| A4 Clozer, Redux's script on the PC, every state line from 5300 (662) | x/z/yaw split from 8156 (813/9868/292 against 786/9894/220), `rand_calls` from 5354 | **662 of 662 equal** outside `rand_calls`; `rand_calls` from 5354 (the vblank period above) |
| A4 Cardon / Lake | 802/802, 974/974 equal | the same |
| CD finishes, cdlag2's 1,227-press script | 1-24 equal | 1-23 equal; **24 a pass early** (6136 against 6137: the 150-tick vblank, below) |
| strict cross-check, every pass 4100-4400 and the sampled even passes 4400-6480 | SAME | SAME (finish 24 shows only at the unsampled pass 6137); first sampled difference 6482, as before |
| P4, the fight's same-moment range | to pass 6480 | the same (no long fight pass on either side) |
| save seals (both saves against Redux's cards) | byte-identical | byte-identical |
| 84 stage moments (28 stage cards) | 80 at 0, 3 at -1, 1 at +2 | the same (every card's CD finish passes identical to cdlag4's) |
| `frame_run.py --cd-timing cpu` | 7 match, 4 acknowledged, 2 unexpected (door-a/b 155 / 438 px) | the same |
| `ramhash_run.py --cd-timing cpu` | PASS 6 of 6 | PASS 6 of 6 |
| switch off: `make pc-ramhash` / `make pc-frame` / `make pc-vram` | 6 of 6 / 13, 6, 7, 0 / 98, 44, 54, 0 | unchanged |

**[R] Gameplay-thread timing under R4 (CD-Q1, 2026-11-28).** A replacement gameplay charge or phase must come from Redux measurements without a fitted
constant or route/pass tuning. Preserve the original setup charge rates, the 150-tick vblank and all comparisons, observers and tolerances. The final
tip must pass all 373 default release milestones. The charged default still requires the complete charged chain. In the train measurement in
`docs/pc-p9.md` (m7-cdphase9), the charged PC spends 21–36 fewer ticks in the threads than Redux on passes 5738–5743. The RTPT counts agree on
5738–5742. Redux spends 80 ticks before scene drawing on 5742 without an RTPT. R4's 684-cycle RTPT charge (inphase2's Redux regression) assigns
about 73 ticks to the 401 actor-draw RTPTs (401 × 684 cycles ÷ 3,763.2 cycles per tick = 72.89 ticks). Redux takes 34 ticks for those RTPTs.
A diagnostic replay of Redux's measured durations restores the input boundary only when started in the lead-in. The measure
therefore supports tracking simulation and drawing work separately and verifying the accumulated phase. R4's runtime calibration stays in force.

**Finish 24: the vblank period** (inphase2 review fix; scratch Redux Lua and gdb on `pc_game` at the main-loop points above, nothing kept). The read is
issued in pass 6097 (`CdControlB` 6) and the last sector's callback issues `Pause` (`CdControl` 9); the finish is seen in the pass after the one in which
`Pause` is issued. On Redux (ticks from each pass's wake) the read goes out 5.4 after the wake of 6097, `Pause` comes 11,403.7 later, the 76 vblanks to the
wake of 6135 take 11,398.4 (149.978 each), so `Pause` falls 10.7 after that wake, while pass 6135 ends 9.5 after it: a margin of 1.2 ticks, and the finish
falls in 6137. The margin is smaller than the vblank period's drift over the same 76 vblanks (0.022 x 76 = 1.67 ticks): with every Redux span kept and a
150-tick vblank, `Pause` would fall 0.47 ticks before the top of 6136 and the finish in 6136. So under the 150-tick vblank the PC's finish 24 is in 6136
whenever its other spans are right; cdlag4's 6137 came from spans that were short on both sides of the edge and cancelled (PC, from the wake: the read
2.0 after it, `Pause` 11,402 later, 11,400 to the wake of 6135, so `Pause` 4.0 after that wake, and pass 6135 ends 5.0 after it; the side that wins
depends on the carried fraction of the charges, which the RTPT charge of earlier passes changed). A scratch build (reverted) with Redux's
149.978-tick vblank under the switch and the RTPT charge kept puts finish 24 in 6137 with a PC margin of 2.0 ticks and leaves finishes 1-23
unchanged. Charging the pass's time outside the threads (inphase2's sized next step) would not help: the 6-tick tail after `Cd_supervise` makes the
margin smaller, not larger. **Acknowledged deviation** (inphase3 review fix, m7-cdflip1 r1): the user's decision of 2026-11-11 11:25
(`docs/lane-rules-route.md` [R4]) keeps the 150-tick vblank (Redux 149.978 and psx-spx 150.43 disagree) and acknowledges Clozer's one-pass CD finish 11 until a
real-console measurement exists. Finish 24 has the same measured cause (76 vblanks at 150 instead of 149.978 ticks) and is acknowledged on the same
terms by the orchestrator's explicit revision of that acceptance, "Orchestrator 2026-11-11 12:25, applying that vblank decision (m7-cdflip1 question 1)"
(`docs/lane-rules-route.md` [R4]; full text `docs/lane-rules-history.md` `### R4`; master f4901034e): PC 6136 against Redux 6137, `cd` 24 against 23 at pass 6137; the RTPT charge
stays and there is no runtime deferral. Neither of inphase2's review's alternatives
fits that decision: at 150 ticks the finish falls in 6136 whenever the PC's spans are right (above), so holding it at 6137 would need spans
that are wrong on both sides again, and deferring the RTPT charge would give back what it bought (P9 on Redux's pass, 57 of 58 tree edges,
Clozer's 8156 split, A4 Clozer equal). Nothing is landed for it.

**The last edges with the switch on** (m7-inphase3 r1; no code change: the switch is inphase2's; scratch Redux Lua and gdb on `pc_game` as above, a
scratch build (reverted) with Redux's 149.978-tick vblank under the switch, nothing kept; measured on the merged tree e2da73fb7). Four edges were left:
- **Finish 24** (6136 against 6137): the vblank period, above.
- **The tree route's one edge** (consumed mask 0 to 512, PC 6503 against Redux 6502; the press is set at the top of 6502): the phase of a chain of
  passes over two vblanks. Redux's tops 6497-6502 do not wait; the top of 6502 comes 1.8 ticks before a vblank, and that vblank's interrupt (5.5
  ticks) lands between `DrawSync(0)` and `Pads_update` (7.2 ticks after the top), so the press is read in 6502. On the PC the top of 6502 comes
  21.5 ticks before the vblank (each of 6499-6501 is 6-7 ticks longer than Redux's, from a chain start that differs), so `Pads_update`, a tick after
  the top, comes first. The vblank period does not move it (scratch: 6503). It is the RTPT predictor's per-pass error summed over the chain, plus
  the vblank interrupt's cost, which the PC does not charge; no narrow fix. Size: the play-phase model of "P9 and Clozer's 8156" (L) with the
  interrupt's cost (about 5.5 ticks a vblank inside the work) charged at the vblank; the oracle left this edge too, so the interrupt part is needed.
- **Clozer's `rand_calls`** (first difference 5354): the vblank period. With the scratch vblank all 662 A4 lines are equal in every field,
  `rand_calls` included (inphase1, without the RTPT charge: 8312).
- **Main Gate's pass 5088** (A2, `Game_work` +0x1D8..+0x1DE): a CD copy a pass apart, partly. On the PC `Cd_state_read_chunks` (the CD loader's
  byte copy) writes +0x1D8..+0x1DF at the end of pass 5088; on Redux +0x1DA..+0x1DE already hold their values at the top of 5088 and +0x1D8
  follows by 5089. The vblank period does not move it (scratch: still 5088 only). **Closed by m7-inphase4** (the ring loop's per-sector CPU
  time; "Main Gate's pass 5088, closed" below).

**Strict cross-check at step 1** (`jev_play.py replay --compare` against a new Redux run of cdlag2's 1,227-press script at step 1, 4100-6482, every
pass observed): every field but `cd` is the same at all 2,382 passes 4100-6481 (the tool leaves `cd` out: the two counters differ by design); the
`cd` field compared separately differs at 6137 (finish 24) and 6481 (finish 25, Redux leaving GAME OVER at 6480, the jingle end); with the scratch
vblank only at 6481. The tree route at step 1 is the consumed mask at every pass 5000-6870: 1,869 of 1,870 passes the same (6502).

| item | off | on, inphase2 (= this task: no code change; re-measured on the merge) | on + 149.978-tick vblank (scratch, not landed) |
|---|---|---|---|
| CD finishes, cdlag2's script (Redux 14, 42, ..., 5114, 6027, 6096, 6137) | 10-20 each 1-5 passes late, 13 and 21 equal (step 1 from 4100); 22-24 at 6551/6609/6612 | 1-23 equal; 24 in 6136 | **1-24 equal** |
| strict cross-check, every pass 4100-6481, all fields but `cd` | from 4120 (2,087 of 2,383 lines differ) | **SAME** to 6481; `cd` at 6137 and 6481 | SAME; `cd` at 6481 |
| P4 (the same script in step with Redux) | to 4119 | to 6481 | to 6481 |
| save seals (both saves against Redux's cards) | 112 bytes each | byte-identical | (not run) |
| 84 stage moments (28 stage cards) | stage 5: 4/14/14, stage 18: 2/2/2 | 80 at 0, 3 at -1, 1 at +2 (every card's finish passes identical to inphase2's) | (not run) |
| P9 tree-actual input edges (58) | UP in 6346, a pass early (p9drift1) | 57 (6502 edge a pass late) | 57 |
| Clozer walk input edges 8000-8200 (3) | (not measured off) | 3 | (not run) |
| A2 `Game_work` 1-5300 | every card from 82 | Cardon, Lake equal; Main Gate 5088; Clozer from 5067 (finish 11) | Cardon, Lake, Clozer equal; Main Gate 5088 (inphase1) |
| A4 every state line from 5300 | Cardon `txt` 7556, Lake x 8078, Clozer 8156 | Cardon 802/802, Lake 974/974, Clozer 662/662 equal outside `rand_calls`; Clozer `rand_calls` from 5354 | Clozer 662/662 in every field |
| `make pc-frame` (off) / `frame_run.py --cd-timing cpu` | 13 moments: 8 match, 5 acknowledged (since r9rule1) | **13 of 13 match** | (not run) |
| `make pc-ramhash` (off) / `ramhash_run.py --cd-timing cpu` | PASS 6 of 6 | PASS 6 of 6 | (not run) |
| `make pc-vram` (off) | 104 scenes: 68 match, 36 acknowledged, 0 unexpected | (not a `pc_game` run with the setting) | |

**Cost of flipping the default** (final, m7-inphase3): one line in `src/pc/game/pc_main.c` (the `--cd-timing` default), nothing for a player.
Re-acknowledgements: `make pc-frame` only: with the switch on all 13 moments match (door-a and door-b too, since r9rule1's R9 fix on
master), so all five entries of `config/pc_frame_acknowledged.yaml` (load-first-slip, door-pre, door-a, door-b, door-end, every one a timing
acknowledgement) are removed and nothing new is acknowledged; this replaces cdlag4's estimate above (door-a/b no longer need a renderer study). `make pc-ramhash`, `make pc-vram`, `make pc-test`, the functests and `pc_cdtest`: none (the functests keep the
hooks off; the switch's own tests are in `pc_cdtest` and `pc_gtetest`). Stale documentation: the figures measured with the switch off (the Jev
cross-check windows, stagepic1's lags, p9drift1's off figures). If Redux's vblank period were chosen as well: S, about 15 lines (a carried
fraction of 820 tenths of a cycle a vblank in `clock.c`, the constant in `cpu_time.h`, the switch's tests), no further re-acknowledgement known.

**For the user's decision** (the default and the vblank period). With `--cd-timing cpu` the PC follows Redux pass for pass over cdlag2's whole
script up to the known jingle end (every compared field, all but `cd`, at every pass 4100-6481; `cd` itself differs at 6137, finish 24,
and 6481, finish 25 at the jingle end), the two save seals are byte-identical, 80 of 84 stage moments land on
Redux's pass, Cardon's and Lake's walks are equal in every field and Clozer's in every field but the `rand()` count; with it off the same script
differs from pass 4120. Flipping the default costs one line plus deleting the five `pc-frame`
acknowledgements (all 13 moments then match). Of the four edges left, two (finish 24 and Clozer's `rand()` count, with Clozer's finish 11) close
only with Redux's 149.978-tick vblank, which psx-spx contradicts (150.43); the other two (the tree route's 6502 edge, Main Gate's 5088) need the
larger play-phase model or more study, whatever the vblank. The coder's recommendation: flip the default to `cpu`, and take the vblank period as a
separate fidelity call.

**The default since 2026-11-11** (m7-cdflip1 r1; the user's decision of 2026-11-11 11:25, `docs/lane-rules-route.md` [R4]). `pc_game` runs with `--cd-timing cpu`
unless told otherwise (`src/pc/game/pc_main.c` enables the CPU-time model and hides the Seek bit before it reads its options); `--cd-timing off`
gives the pre-2026-11-11 run for comparisons (it prints `pc_game: cd timing: off (...)`) and replays it byte for byte (the area-3 route's
state log, 10,310 passes, identical to the old default's; the new default's identical to the old `--cd-timing cpu`'s). The model itself stays off
until enabled, so the function tests, `pc_cdtest` and `pc_gtetest` are unchanged (only `pc_game` links `pc_main.c`). The vblank period stays
**150 ticks** (60 Hz, "Clock and pad"). What moved:

| check | before (default `off`) | after (default `cpu`) |
|---|---|---|
| `make pc-frame` | 13 moments: 8 match, 5 acknowledged (load-first-slip, door-pre, door-a, door-b, door-end; all class timing) | **13 match, 0 acknowledged**; `config/pc_frame_acknowledged.yaml` is empty (`frame_run.py --cd-timing off` needs the five back: the file before m7-cdflip1) |
| `make pc-ramhash` | PASS 6 of 6 | PASS 6 of 6 (5 `timing`-class words still masked) |
| `make pc-vram` | 104 scenes: 68 match, 36 acknowledged | not a `pc_game` run (`pc_gpusoft`): unchanged by construction |
| `pc_cdtest`, `pc_gtetest`, function tests | PASS | the same binaries (no `pc_main.c`): unchanged; `pc_cdtest` 35,341 checks, `pc_gtetest` 807 |
| tool tests (`test_jev_play`, `test_pc_frame`, `test_pc_ramhash`, `test_redux_ramhash`, `test_ramhash_compare`) | pass | 912 passed, 6 skipped (help texts and one comment only) |
| lane6's 15 New Game press routes (`config/pc_play_*.press`, pass moments) | their documented end states | **every one leaves its route at pass 1680** (`death` at 1500): the first fight, where the scripts' headers already say Redux stops following them (`rand()`); the PC now behaves as Redux does there. They replay as made with `--cd-timing off` |
| `config/pc_play_death.press` | hp 0 at 2190, GAME OVER (gmode 9) at 2440 | hp 0 at 2340, no GAME OVER by pass 5000 (no second hit at hp 0) |
| `config/pc_play_savepoint*.press` (`cd:N+K` moments) | three saves, `savesum_check` 3 ok | on the documented card (made with `off`): all presses go down, 3 saves ok, the same end state (`rand_calls` 5,826 against 5,827); the card's generator (`pc_play_citygate.press --save-at pass:26560`) needs `--cd-timing off` |

**Main Gate's pass 5088, closed** (m7-inphase4 r1). A Redux trace of Main Gate's card over 5030-5100 (`-interpreter`, Exec breakpoints on
`CdControlB`, the ring callback, `Cd_state_read_chunks`'s entry and the slot release at its `next:` label, `Cd_supervise` and the loop's wake, each with
`PCSX.getCPUCycles()`) against the PC's (gdb on `pc_game`, the drive model's clock) gives the cause. Redux takes the sound slot's record header
(ring slot 9, type 5: `D_800C1CC8[4].id`/`.w4`, +0x1DA..+0x1DF) in pass 5087 and the bank's head (`SsVabOpenHeadSticky`, `.v` at +0x1D8) in
5088; the PC took both in 5088. The PC ran one sector behind from the stream's start at 5044: Redux enters `Cd_state_read_chunks` 3.3 ticks after the
loop's wake and its ring loop spends real time on each sector (the copy of a whole sector by `func_800176DC` is 3,725 cycles, a sector of a
bank's body sent to the SPU 6,638), so a sector that the drive delivers while the loop works is taken in the same pass; on the PC the loop cost
nothing, and the sector that arrived 2-3 ticks after the loop's entry waited a pass. Redux's per-sector costs (cycles, the loop's turn
included): sector copy 3,725 (41 of 55 turns; 14 at 3,784), bank body 6,638 (82 of 110; 26 at 6,697), a
`LoadImage` block about 969, record headers 300-900, the bank's head open about 16,689; a ring interrupt inside the loop adds 1,900-4,000.

The fix charges the two that dominate, at `PC_HOOK` sites in the FUNCTIONAL `Cd_state_read_chunks`'s ring loop, behind the CPU-time model
(`PC_CPU_SECTOR_COPY_DECICYCLES` 37250 and `PC_CPU_VAB_BODY_DECICYCLES` 66380 in `src/pc/runtime/cpu_time.h`; `pc_cpu_time_charge` advances
whole ticks, so a sector that arrives during the charge is in the ring when the loop looks again, as on the PS1). PS1 code is unchanged
(`make check`). Over 5030-5100 the passes whose consumed ring slots differ from Redux's fall from 46 of 65 to 5 of 65: 5069/5070 and
5078/5079 are one-sector early catches on the PC that re-converge a pass later (the PC's sectors still come 1-3 ticks earlier against the
loop's entry: its `ReadN` is issued at the wake, Redux's 3.6 ticks later, plus the vblank period's drift), and 5100 is the window's edge;
no state field shows them. The other costs (headers, `LoadImage`, the head open) are not charged: no compared field needs them.

Every earlier row re-checked with the fix (the default `cpu`; "before" is m7-inphase3's final run of the same inputs):

| item | before (inphase3 / cdflip1) | with the fix |
|---|---|---|
| A2 `Game_work` 1-5300 (ahead1's four cards against Redux) | Cardon, Lake equal; Main Gate 5088; Clozer from 5067 (finish 11, the vblank period) | Cardon, Lake equal; **Main Gate equal at all 5,300 passes**; Clozer from 5067 (unchanged) |
| CD finishes 1-25, cdlag2's script (step 1 to 12000) | 1-23 equal; 24 in 6136 | the same: the state log is byte-identical (12,002 lines) |
| strict cross-check, every pass 4100-6481, all fields but `cd` | SAME to 6481; `cd` at 6137 and 6481 | the same: SAME to 6481 (the tool's first difference is 6482, the end pass, Redux's state there empty, as before); the PC's log byte-identical to inphase3's, off's too |
| P9 tree-actual route 4990-6880 (consumed mask every pass, 58 edges) | 57 of 58; 1,869 of 1,870 passes (6502) | the same (the per-pass file is byte-identical) |
| A4 every state line from 5300 | Cardon 802/802, Lake 974/974, Clozer 662/662 outside `rand_calls` (from 5354) | the same |
| 84 stage moments (28 stage cards, 10,000 passes each) | 80 at 0, 3 at -1, 1 at +2 | 27 cards' state logs byte-identical; stage 29's differs at one pass: its finish 14 at 6989, Redux's pass (was 6990); every other field equal at all 10,000 passes |
| `make pc-frame` | 13 of 13 match, 0 acknowledged | 13 of 13 match, 0 acknowledged |
| `make pc-ramhash` | PASS 6 of 6 | PASS 6 of 6 |
| `--cd-timing off`: `frame_run.py` with the five acknowledgements before m7-cdflip1; Main Gate's A2 watch | 8 match, 5 acknowledged | 8 match, 5 acknowledged; Main Gate's watch byte-identical before and after (the hooks charge only under the model) |

**Acknowledged deviations of the default** (until a real-console measurement exists):
- **The vblank period**: 150 ticks against Redux's 149.978 (564,398 cycles) and psx-spx's 150.43 (59.826 Hz); the three disagree, and the user kept 150.
  S20 stretches the Redux R4a comparison reference by 564,480/564,398 (R-Q5 option 4, 2026-11-29).
  [S20 cadence correction](sound-d9-reverb.md#s20-reference-cadence-m7-s20scale1).
  Its edges: Clozer's CD finish 11 one pass early (PC 5065 against 5066, `Game_work` from 5067; "Clozer's finish 11" above), Clozer's
  `rand_calls` from pass 5354, and finish 24 of cdlag2's script one pass early (6136 against 6137, `cd` 24 against 23 at 6137; "Finish 24"
  above; acknowledged by "Orchestrator 2026-11-11 12:25", `docs/lane-rules-route.md` [R4]). A scratch 149.978-tick vblank closes all three (inphase1, inphase3; not landed).
- **The Seek bit**: the default follows **Redux** (no Seek bit; a read shows Read from its first response, as Redux's status reads), not psx-spx,
  whose "only ONE of these bits can be set at a time" gives Seek during a read's implicit seek. The drive model keeps psx-spx's bit
  (`pc_cd_set_seek_bit`, `docs/pc-cd.md`); `--cd-timing off` shows it. So the 2026-10-07 "kept on purpose" ruling of "Same-moment frames" now
  holds only for `--cd-timing off`, and the psx-spx-first rule has one more acknowledged Redux-side choice, the user's.
- **A2 pass 82, the CD edge** (m7-inphase6): `Game_work` +0x1B8/+0x1B9 change one pass early (81 against Redux's 82) on all four of ahead1's cards, since
  `VSync(1)` charges its 65 measured cycles: the drive's sectors fall on whole ticks on the PC, and BASE matched that pass only by a 38-cycle margin
  (Redux's is 2.6 ticks). Acknowledged by "Orchestrator 2026-11-11 17:00" (`docs/lane-rules-route.md` [R4]) until the drive's time is fractional (sized M in
  m7-inphase5, not scheduled before 1.0); "VSync(1) and the loop head's library calls" below.
- Not a deviation of the default, but the open edge with it on: the tree route's input edge at 6502 (chain phase): "The last edges with the
  switch on" above. Main Gate's pass 5088 was the other one until m7-inphase4 closed it ("Main Gate's pass 5088, closed").

**VSync(1) and the loop head's library calls** (m7-inphase5 measured, m7-inphase6 r1 landed; `docs/pc-p9.md`, "Scene 2's press under cpu"
and "Scene 2 in the gate"). Under the switch a `VSync(1)` charged a whole tick (A4), 21 calls a play pass, 20.3 of the 32.4 ticks by which
the PC's play pass outran Redux's in scene 2; from pass 6020 its top no longer waited, and the press was read a pass late. Redux measures
(`-interpreter`, from the call's `jal` to its return, scene 2's card, every call the same in passes 40-140 and 5995-6025; `VSync(1)`
over 14,721 calls in 5500-6200, 57 from entry plus 8 for the call):

| call (model on) | cycles | constant (`src/pc/runtime/cpu_time.h`) |
|---|---|---|
| `VSync(1)` (instead of its tick) | 65 | `PC_CPU_VSYNC_POLL_DECICYCLES` |
| `DrawSync(0)` / `DrawSync(1)` | 231 / 131 | `PC_CPU_DRAWSYNC0_DECICYCLES` / `PC_CPU_DRAWSYNC1_DECICYCLES` |
| `ResetGraph(1)` (other modes unmeasured: none) | 231 | `PC_CPU_RESETGRAPH1_DECICYCLES` |
| `PutDispEnv` / `PutDrawEnv` | 701 / 1,248 | `PC_CPU_PUTDISPENV_DECICYCLES` / `PC_CPU_PUTDRAWENV_DECICYCLES` |
| `DrawOTag` (the call; the transfer runs on its own) | 424 | `PC_CPU_DRAWOTAG_DECICYCLES` |
| `ClearOTagR(ot, n)` (fit through n 8 / 0x200 / 0x1000: 277 / 714 / 4,339) | 238 + n | `PC_CPU_CLEAROTAGR_BASE_DECICYCLES`, `..._ENTRY_DECICYCLES` |

With the model off nothing changes (`VSync(1)` a tick, the calls free; `pc_cdtest` checks both). Re-measured on the merged tree (BASE
`4af51873f` against the charge): scene 2's trace 1,114 passes differ (from 6021) → **0 of 7,134**; `make pc-frame` 17 of 17 → **18 of 18**
(`scene2-flutter`, `cd:24+19`, added); A2 Cardon, Lake and Main Gate 0 → 1 (pass 82, acknowledged above), Clozer 234 → 235; the tree route's
57 of 58 edges, cdlag2's 12,000-pass log (CD finishes 1-37), the strict cross-check and lane1's Lake waves log byte-identical; `make pc-ramhash`
PASS 6 of 6 both; `make release-check` 93 of 94 (`seg_lake_waves` fails the same way on BASE, so it is not moved by the charge).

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

**The moment.** The two events are the game's own hooks: the top of a pass of the frame loop (`PC_HOOK(frame)` on the PC; on Redux the same instruction, `Game_run_frame_loop + 0x58`,
checked against the built EXE: `lbu $v1, 0($s2)` after the `addiu $s1` that ends the set-up) and an entry of `Cd_request_finish` (`PC_HOOK(checkpoint)`; an Exec breakpoint on
Redux). A moment is `pass:P` (the P-th arrival at the loop top, 1-based, counted from the entry of `main`) or `cd:N+K` (the K-th loop top after the N-th entry of
`Cd_request_finish`, K >= 1). The frame is read at the loop top, i.e. what the display shows when the pass starts. `config/pc_frame_moments.yaml` lists the moments (name, spec, one line).

**Card moments (m7-cardframe1).** A moment past the first fight is out of reach of a few presses from power-on, so the list may name a card:
`card: NAME` takes the moment after Continue from card 1, in runs of its own on both sides, from the same card bytes. The `cards:` entry
NAME is a committed press file played from power-on and a save at one `pass:P` (optionally forged with `stage`/`entry`/`pos`/`car`, the last the stage and area the saved support car is parked in, under the
`cd_timing` the press file was recorded with); `tools/pc/frame_card.py` makes it with pc_game's own card generator and caches it under
`build/pc/frame/cards/`, keyed by the program, the press file and the arguments. The making is deterministic: the boss card and the
area-4 card come out byte for byte as m7-p9pics1 and m7-gpunear1 made them. Redux gets a fresh copy in slot 1 per boot, the PC the file
as a scratch card; `redux.json` records each card's SHA-256, and a changed card asks for a new reference. The cards are game output and
never committed (`docs/commands.md`, `make pc-frame`). `ruin-boss` and `island-top` (m7-cardframe4, with the Kattelox route's `cpu` recording) are made under `cpu`, the game's default; `town`
(`town-scene2`) stays `off`, since its route was recorded under `off` and stalls under `cpu` (m7-cardframe3, `docs/pc-p9.md`, "Cards under cpu").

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
| `ACK <name>: N px differ, bbox, max channel difference [<class>/<R items>: reason]` | listed in `config/pc_frame_acknowledged.yaml` (class `gpu` with the R items of `docs/pc-redux.md`, "What Redux does", `timing`, `functional`; reason; pixel count; a changed count is a DIFF; a listed moment that now matches prints a `note:`) |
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
   gradient it copied from Redux (R9), which `docs/pc-redux.md` ("What Redux does", R9; "Uncertain") lists as inexact "at ties". That fits, but a replay of this quad through `make pc-vram`'s player (VRAM plus the words) was
   not done, so it is an attribution by geometry, not a proof, and it is **not acknowledged**.
4. **The title logo, `cd:9+300`** (Redux pass 3,717, PC 3,719: the constant 2; 322 px, rows 201-224, max channel difference 156; the state words agree). Every differing pixel lies on
   two primitives of the frame, and both are exact ties of the interpolation. (a) The background is an untextured Gouraud quad (`GP0 38h`, y 162-240) whose green goes from 0 to 255:
   at row 201 it is 255 * 39 / 78 = 127.5 exactly; 127 and 128 fall on different 5-bit steps (15 and 16), so the whole row differs by one step (ours 123, Redux 132 in 8-bit green). The
   other tie rows, 175 and 227 (42.5, 212.5), fall inside one step and cannot differ. (b) The text is a 1:1 modulated textured quad (`GP0 2Ch`, 256 x 24 texels on 256 x 24 pixels):
   u runs 0..255 over 256 pixels, so u = 255/2 at x = 160, the only column with a tie. Redux samples texel 159's column (the pixels equal their left neighbours'), `gpu_soft` texel
   161's; only the two rows whose neighbouring texels differ show it: (160,222) and (160,224). That is the "inexact at ties" residual of R9 that `config/pc_vram_acknowledged.yaml`
   lists scene by scene (`gouraud-quad`, `tex-quad-*`), so it is acknowledged here as class `gpu`, R9, 322 px (not a replay of these two primitives through `make pc-vram`'s player:
   the arithmetic above is the demonstration, and a count that moves is a DIFF). **Task r9rule1:** with R9's exact rule the title logo
   and `menu-new-game` (item 7) MATCH; both acknowledgements are removed. The door moments' pixels were R9 too: `door-pre` 70 → 0 and
   `door-end` 52 → 0 px (every changed PC pixel now equals Redux's; the state words still differ, so they stay class timing with
   px 0); `door-a` against Redux's `door-b` 6,195 → 6,075 and `door-b` against Redux's `door-a` 11,086 → 11,139: these compare
   with another moment's picture, so a renderer pixel that now equals Redux's own can stop equalling the neighbour moment's
   (`door-b`: 64 PC pixels changed, 5 now agree with Redux's `door-a`, 58 no longer do).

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

7. **Buffer phase: the New Game menu, the load and the door scene** (M7 task m7-bufphase; the moments `menu-new-game` to `door-end` of the shipped list, with the `press:` list: START at `cd:9+400` and `cd:9+700`).
   The finding of 2026-10-05 (the PC shows the other display buffer at the door scene, `cd:12+940..1010`) is a **phase slip that starts at the 12th `Cd_request_finish`** and is a model difference
   the port keeps on purpose (case b of the task; no runtime code changed).
   *Bisect* (Redux with `redux/frame_probe.lua`'s pass trace, `tools/pc/redux_frametrace.py`, one boot to `cd:12+30`, ~170 s; the PC with `tools/pc/frametrace_pc.py` (gdb with `tools/pc/frametrace_gdb.py`), ~85 s for 4,400 passes). The pass at which the N-th
   `Cd_request_finish` is entered, Redux / PC (the offset): CD 2 43/44 (+1), 3 132/133, 4 175/176, 5 186/187, 6 195/196 (+1), 7 203/205 (+2), 8 3,329/3,331, 9 3,418/3,420, 10 4,229/4,231,
   11 4,253/4,255 (+2), **12 4,258/4,261 (+3)**. The loop flips the buffer every pass (`buf = *sp0 ^ 1`), so equal `cd:N+K` moments show the same buffer exactly while the offset is even:
   `load-last-agree` (`cd:11+5`, Redux pass 4,257 / PC 4,259, buf 0 both) agrees, `load-first-slip` (`cd:12+1`, Redux 4,258 buf 1 / PC 4,261 buf 0; db `0x800c0cd8`/`0x800c0c48`, sy 256/0) is the first moment that differs, and every later
   moment keeps the other buffer (door scene: `cd:12+940` Redux pass 5,197 buf 0 / PC 5,200 buf 1; `+954`, `+955`, `+1010` the same). Pictures: black on both sides at `cd:12+1`; `door-pre` and `door-end` are the same scene (70 and 52 px of animation phase);
   `door-a`/`door-b` are the two halves of the scene's every-pass alternation (corridor shot / dark frame), so the PC's `door-a` is the picture of Redux's `door-b` (6,195 px) and the other way (11,086 px): at one name every pixel differs, 76,800 px.
   *Event between the last agreeing and the first differing moment*: the four commands of the XA stream read (`CdControlB` Setmode 14, Setfilter 13, Setloc 2, ReadS 27) issued by the loader state machine, and then its wait for status bit 0x20.
   Redux issues the four in pass 4,257 and enters `Cd_request_finish` in the same pass (status 0x22 read at once). The PC issues them in the same pass, then runs one more pass (`CdControlB` GetStat 1, GetlocP 17) and enters `Cd_request_finish` a pass
   later (status 0x42, the Seek bit, then 0x22).
   *Counts* (per pass, both sides): 1 `DrawSync(1)`, 2 `DrawSync(0)`, 1 `DrawOTag`, 1 `PutDispEnv` (while `Frame_skip_put_env` is 0) and `VSync(1)` 1-21 times; Redux additionally `VSync(-1)` 45-90 times a pass (the original library's own polling, which the
   HLE does not call), and a few heavy passes (pass 4,253: 16 vblanks, followed by a 0-vblank pass), where every PC pass is exactly 2 vblanks (the virtual clock, "Clock and pad"). Between `cd:11` and `cd:12` Redux takes 22 vblanks in 5 passes,
   the PC 12 vblanks in 6 passes.
   *Cause.* `src/pc/cd/cd_drive.c` follows psx-spx: the first response of ReadN/ReadS after a Setloc carries the Seek bit (0x40) until the first sector, and Read (0x20) only afterwards. Redux never shows Seek (the deviation Q3/Q5 of
   "Measured record", kept on the user's hybrid ruling of 2026-10-02: psx-spx wins where Redux contradicts it). The loader (`Cd_state_read_range`, state 3) polls the status for 0x20, so on the PC it finds it one pass later than on Redux. Tried and
   reverted: giving the first response Redux's status; the offset is then +1 at `cd:2..12` throughout (odd), so all buffer phases would flip, the title-logo included (it agrees today by the +2 of the offset at CD 9). The pass counts
   per CD event are thus a model property, not a bug of one pass: the PC's pass is not the Redux pass, and the state words that differ at these moments are the buffer index, its address and the display start (buf, db, sy) only.
   *Acknowledged* (`config/pc_frame_acknowledged.yaml`, class `timing`): `load-first-slip` (0 px), `door-pre` (70), `door-a`, `door-b` and `door-end` (52); the entry's optional `state: [buf, db, sy]` lists the state words the
   moment may differ in (never the stage, the window word, the display mode or the pass counter; the pixel count is judged as before, and a listed word that now agrees is a note). **`door-a` and `door-b`** are judged by an
   explicit alternate-image reference, `alt:`: the PC's `door-a` is compared with the Redux picture of `door-b` (pinned 6,195 px) and the PC's `door-b` with Redux's `door-a` (pinned 11,086 px); the same-moment state words are still compared
   (and the same-moment pixel count is printed, 76,800, not pinned), so a solid, unrelated or merely same-moment frame is a DIFF (tests: `tests/test_pc_frame.py`, `test_a_solid_or_unrelated_frame_fails_an_alt_moment`). `alt` belongs to class `timing` with `state`;
   its target must be another moment of the list, whose Redux picture is loaded even when `--only` leaves that moment out. `menu-new-game` (`cd:9+500`, 320 px, row 201)
   is class `gpu`, R9, by the geometry of item 5 (not replayed). The other new moments match.
   *Kept on purpose.* The Seek bit stays as psx-spx has it (the user's hybrid rule of 2026-10-02; orchestrator ruling on the bufphase question, 2026-10-07): no runtime change, the phase slip is acknowledged, not fixed.
   *Since 2026-11-11* (m7-cdflip1, the user's decision): `pc_game` hides the bit by default (`--cd-timing cpu`, Redux's status), all 13 moments match and the five
   acknowledgements are gone; the slip above, and its acknowledgements, belong to `--cd-timing off` only ("The default since 2026-11-11").

Result (`make pc-frame`): `pc-frame: 13 moments, 6 match, 7 acknowledged, 0 unexpected, 0 pending (Redux 6a5223a1 -interpreter -softgpu)`; the Redux side (`REDUX=1 make pc-frame`: two boots, 249 s and 202 s, ~8 min with the PC run) now runs
`MML_SMOKE_LIVE_FRAMES=1000000` (the smoke's own 450-frame end of a run would cut off the door scene); ~30 s with `redux.json` kept. The pictures are game output under `build/` and are not committed.

**Buffer phase: rerun.** `tools/pc/redux_frametrace.py --until cd:12+30 --moments FILE` (a moments file with the `press:` list; `MML_SMOKE_LIVE_FRAMES` is set by it) writes `build/pc/bufphase/redux.trace`; the PC's is
`tools/pc/frametrace_pc.py --frames 4400 --moments FILE` (`build/pc/bufphase/pc.trace`, gdb's output beside it as `pc.trace.log`; `--name`, `--out`, `--timeout`, default 600 s). Both print `T <pass> cd=.. since=.. buf=.. counter=.. ..` at each loop top
and `C ..` at each `Cd_request_finish`; the files are game-derived measurements (counts and state words only) and stay under `build/`.
*Evidence rules.* Each trace ends with a completion marker `E lines=L tops=T cds=C pass=P` (the counters of every line before it); `redux_frame.validate_trace` judges a file: the marker is the last line and its counters are the file's own, the `T` lines are the
passes 1, 2, ... in order, each `cd=` is the number of `C` lines before it, and for a Redux trace the stopping moment's pass carries the moment's own `cd` and `since`. `redux_frametrace.py` also parses and validates the probe's log
(`validate_log`: the `end` line, no probe error, every press down once, the moment reached) and exits 1 on a missing, empty, cut-off, error-bearing or short trace, a failed trace write, flush or close in the probe (noted as a probe error, so `end errors=N`),
or a run that wrote no trace. `frametrace_pc.py` runs `gdb -batch -nx` and its program as a process group with a timeout and the project's signal handling (`smoke.kill_group`: SIGTERM, SIGKILL after `--grace`): a stalled run, an interruption (exit 128 + signal)
or a bad exit keeps the partial trace and the log and fails; a pass needs gdb's exit 0 after the program's `pc_game: frames N reached` and a whole trace through pass N.
*Output safety.* Both entry points check their outputs before anything starts (`under_build`, `checked_destination`: under `build/` by spelling, no link on the way or as the final file, an existing file a plain file with one hard link) and publish all or nothing
(`publish_bytes`); an unsafe path is exit 2 with nothing created. `frametrace_gdb.py` has no path of its own: the runner creates the trace as an exclusive file in a private scratch directory and hands gdb the open descriptor (`TRACE_FD`), which the script
`fstat`-checks (regular file, one link) and refuses to start without. Tests: `tests/test_frametrace.py` (the validator, the Redux wrapper with `run_once` mocked, the probe's trace under libluajit incl. a failing write on `/dev/full`, the runner with a fake debugger:
confinement refusals, a stalled inferior, an interruption, the gdb script's refusals under the real gdb).

**Other moments.** `make pc-frame` takes the list from `config/pc_frame_moments.yaml`; `.venv/bin/python tools/pc/redux_frame.py --moments FILE` and `frame_run.py --moments FILE --only NAME`
take another list (the same format) for a sweep; add a moment to the shipped list only when it matches or the difference is explained as above. The airship's 1-6 pixel differences (item 3)
may be the same tie class (the sprite is a 1:1-ish textured quad whose gradient steps over many texels); that is open until a frame is analysed the way item 4 was.

Tests: `tests/test_pc_frame.py` (the grammar, the picture conversions and PNG reader, the probe log and its validation, the runner with Redux mocked, `frame_run.py`'s comparison and CLI with `pc_game`
mocked, the real `pc_game`'s `--dump-at` argument errors, static checks of the probe), the C side in `pc_padtest` (`pc_moment_parse`, `pc_moment_met`, the pass observer, the counters).

## GPU input capture

Measured for M7 task r9cloud-r1 ("is the cloud-edge difference at `cd:12+1100` gpu_soft's R9 residual?"). The tool is `.venv/bin/python tools/pc/redux_gpucap.py` (a row in `docs/commands.md`);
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

This section now lives in its own file: **`docs/pc-functests.md`**.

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

Real code converted so far (M6 task 4): the loader's two EXE address tables (`Cd_enqueue_4_id`, `Cd_enqueue_7_id`; `Cd_chunk_file_tables`,
`Cd_chunk_record_tables`) and the `Weapon_slot_stat_tables` table (`Weapon_get_slot_max_charge`) are `u32` tables followed with `PS1_P`: C1, because they are
initialised data in the EXE that is only read. `Map_draw_marker_frame` is the first function that builds an ordering-table link
(`addPrim`). Not converted, on purpose: pointers the game creates and moves at run time stay pointers (C2/C8, acknowledged in
`config/pc_lint_acknowledged.yaml`): the record-stack cursor `Actor_pose_stack_top`, the slot `Sound_reverb_preset_address` that holds a computed
pointer into `Sound_reverb_presets`, and the read-destination cursor `Cd_read_dest` (advanced by the read callbacks; the only enqueuer
of a destination, `Cd_enqueue_1`, has no caller in the code, so no disc/EXE origin is known), besides `Cd_cur_request`,
`Cd_request_tail`, `Cd_dispatch_routines` and `Sound_queue_tail`.
m7-sweep63 (decomp lane, r1): six title draw set-ups MATCHING; see docs/hard/hard-m7-sweep63.md.

## Extern object-bounds and decl-vs-decl alias hazards (`m7-pcbounds1 r1` / `m7-pcbounds1fix r1`)

On the PC build (`-O2 -fno-strict-aliasing`), `-fno-strict-aliasing` disables TBAA but **not** two object-based GCC alias analyses:
1. **Pointer vs. declared object bounds:** for any complete-type `extern` (scalar, struct/union, or fixed-size array `T[N]`), GCC assumes no valid pointer can reach outside `[0, sizeof(extern))`; for an incomplete array `extern T D_xxx[]`, GCC assumes no valid pointer can reach before offset `0` (`[0, PTRDIFF_MAX]`). In `func_8002C8CC` (`docs/hard/hard-m7-mainpromo3.md`), storing to scalar `extern s32 Shadow_queue_count` allowed `gcc-12`/`gcc-13` RTL `sched2` to hoist the store across an overlapping `PS1-layout` pointer load (`actor + 0x16`), failing on the farm while passing locally on `gcc 15.2.0`.
2. **Decl-vs-decl disambiguation (two distinct `extern` names for one region):** GCC's alias oracle (`compare_base_decls` / `symtab_node::equal_address_to`) treats any two distinct global declarations as never overlapping, whatever their sizes—including two unsized incomplete arrays `extern u8 C[], D[]`. Positive offsets of an incomplete `[]` extern that land on another named extern are just as exposed as negative offsets or scalar overruns. Standalone probe (`.team/m7-pcbounds1fix-r1-objdump.txt`, `gcc-12`, `gcc-13`, and host `gcc 15.2.0`, `-O2 -fno-strict-aliasing`): both `extern u8 A[]; extern u8 B; B = 1; A[0x64] = 2; return B;` and `extern u8 C[], D[]; D[0] = 1; C[0x64] = 2; return D[0];` fold the return value to constant `$1` on all three compilers.

**Remedies by class:**
- **Pointer-vs-decl overlap** (one access through an `extern`, the other through an opaque/caller pointer such as `actor + 0x16` in `func_8002C8CC`): an unsized incomplete array view (`extern T D_xxx[]`, or `extern T D_xxx_view[] __asm__("D_xxx")`) starting at or before the lowest accessed byte clears `DECL_SIZE` / `MEM_NOTRAP_P`, or route the access through `PS1_P` / `ps1ram`.
- **Decl-vs-decl overlap** (two distinct `extern` names covering the same region, whether sized or unsized `[]`, e.g. `Camera_probe_origin`/`62`/`64` read as 8 bytes or `PL_WORK` at `D_800B51B0` alongside `Player_life_max`): an unsized `[]` view does **not** fix this. The fix for both mechanisms is **one declared object covering the region** (a single struct or array `extern`, with all overlapping accesses through that one name), or routing through `PS1_P` / `ps1ram` (sound while the PC build has no LTO), or an opaque compiler barrier.

`PS1_RAM_REF(T, lv)` is the house form for the opaque `PS1_P` route (no LTO): it preserves the original PS1 lvalue tokens without splat/symbol changes. The PC compiler derives width, sign and qualifiers from `lv`; keep `T` identical to its declared scalar type for the C99 lint parser.

### Existing-check coverage
No existing check catches either mechanism across the tree:
- `tools/pc/pc_check.py` (`make pc-check`) checks host compile (`-Wint-to-pointer-cast -Wpointer-to-int-cast -Wtype-limits -Werror`), textual `addr`/`otmask`, and `extern-ptr`; its companions (`xdeclcheck.py`, `signidx.py`, `nullslot.py`) do not check extern bounds or decl-vs-decl overlap.
- `tools/devicelint.py` does not catch it (`D8` covers `(u8 *)&p->a + k` on struct fields and overlapping record-type externs while explicitly allowing scalar/byte-array externs; `D17` only rejects `scalar-extern`/`bound-overrun` in `FAKEMATCH` marker text).
- `docs/PLAN.md` §2.7 C7 is a prose rule against untagged byte-offset arithmetic across record boundaries; a `/* PS1-layout */` comment does not stop GCC object-bounds or decl-vs-decl reordering.
- `tools/extentlint.py` (range-only, not part of `make pc-check` or `make hygiene`) covers only narrow textual subsets on newly added declarations: check 2 (`&D_x` on an added scalar `extern`), check 3b (`(T *)&D_x` wider than a same-file scalar `extern`), and check 6 (literal `D_x[K]` with `K >= N` on a same-file `D_x[N]`). It misses pre-existing externs, header-declared externs, named globals, casts with offsets, negative offsets on `extern T[]`, `call` arguments to multi-byte callees, and distinct extern names overlapping in one function.

### Census method and counts (`src/main` and `src/ovl`)
Preprocessed all **226** `.c` files (**10,038** functions) in `src/main` and `src/ovl` with `tools/pc/pc_check.py`'s PC flags (`-DVERSION_PC -DNON_MATCHING -DM2CTX -DPS1_NO_GENERIC`) and walked the `m2c_pycparser` AST using `pc_check.UnitTypes` (`0` parse errors, `0` non-incomplete externs with unresolved size). Rerunnable script: `.team/m7-pcbounds1fix-r1-census.py`; full reproduced table: `.team/m7-pcbounds1fix-r1-census.txt`.
Exclusions (applied across all three passes):
- `PS1_A(&G)` / `ps1_from_host(&G)` / `ps1_to_host(...)`: out-of-line helpers in `include/ps1ptr.h` hide pointer provenance from GCC's alias oracle (holds only while the PC build has no LTO).
- Verified in-bounds 1-byte helpers: `PS1_SET_BYTE_PAIR` on `Load_halfword_buf_hi` (0-offset byte store on PC) and `&Cd_mode` passed to `CdControl*` / `Cd_control_b_retry` (1-byte mode argument).

Results:
- **Pass 1 — complete-type `extern`s reaching past declared size** (pointer arithmetic, indexing, deref, wider casts, struct field offsets, `memcpy`/`memset`/`bzero`, and call arguments passing `&scalar` or a pointer to a wider callee parameter): **45 sites** in the `m7-pcbounds1fix` census (44 MATCHING, 1 FUNCTIONAL, 0 FAKEMATCH, 0 PC); `m7-pcbounds2` keeps the 2 `src/ovl/st0f/area_spawns_and_near_actors.c:114, 117` indirect calls passing `&D_800989F8` (`s32`, 4 B) to `StgArgFnR`/`StgArgFn` (`s32 *`) as `R3-low` (**47 sites** total) because the indirect target `St0f_spawn_list_early_set_FF_4D24_0` casts `s32 *` to `StgRec *` and reads `rec->f04`:
  - **R1-high (3 sites — store + load/call through different names to one region in the same function):**
    - `src/main/camera.c:771` `Camera_scene_step` (FUNCTIONAL): writes `Camera_probe_origin`, `D_80098662`, `D_80098664` (`extern s16`, 2 B each), then calls `Map_probe_move_blocked((u8 *)&Camera_probe_origin, (u8 *)&Camera_probe_origin, ...)` (reads 8 B `Bytes8`).
    - `src/main/memcard_save.c:1026` `Card_screen_step` (MATCHING): writes `D_80098912[0]`, `D_80098918[0]`, `D_8009891A[0]` and reads `Card_screen_state`, then casts `(ScreenWork *)&Card_screen_work` (2 B → 20 B) for `ScreenFn`.
    - `src/ovl/st09/leapers.c:450` `St09_update_pacing_object` (MATCHING): writes `D_8011E9B8[0]`, `D_8011E9BC`, `D_8011E9C0`, then casts `(VECTOR *)D_8011E9B8` (12 B → 16 B) for `ScaleMatrix`.
  - **R2-medium (1 site — in-function dynamic pointer arithmetic past scalar extern):**
    - `src/ovl/st0a/woods_scenes_and_hopper.c:110` `St0a_setup_area_locks` (MATCHING): `((u8 *)&D_80114EF0) + D_800C1B62[0] * 8` (4 B → `8*area + 8` B) passed to `Scene_apply_area_lock_rows`.
  - **R3-low (41 sites — `&scalar` passed to multi-byte callees with no same-function aliasing stores):** all MATCHING (`Scene_apply_area_lock_rows` 8 B: 19 sites; `Map_cell_tile_attr` 6 B: 11 sites; `Scene_spawn_record`/`Scene_spawn_preserving_slot` 20 B: 8 sites; `Scene_spawn_list` 8 B: 3 sites).
- **Pass 2 — incomplete-array `extern T D_xxx[]` accessed at negative offset (`< 0`):** **11 sites** (9 MATCHING, 2 FUNCTIONAL, 0 FAKEMATCH, 0 PC) across 8 functions in 6 `src/main` files (`Game_display_setup`, `Backdrop_draw_layers`, `Fog_restore_stage`, `Camera_scene_reset`, `Stage_choice_init`, `Stage_prepare_downtown_city_hall`, `Moji_cmd_E7_call_stock_choice`, `Map_visit_init`). `gcc-12`/`gcc-13` emit `-Wstringop-overflow` on `Camera_scene_reset` (`D_8009A598 - 15`, offset `-60`) and `Stage_choice_init` (`*choice_word--` from `D_800BE1B4`, offset `-3580`).
- **Pass 3 — distinct `extern` names (`G1 != G2`) with overlapping byte ranges in the same function (`>= 1` store or non-`const` call arg):** per function, each outermost lvalue / `memcpy`/`memset`/`bzero` / call pointer argument is mapped to its PS1 byte range (`build/pc/syms.ld` `PROVIDE` offsets + `config/symbols.us.*.txt` + `D_80XXXXXX` fallback, plus constant offset and access width; dynamic indices on incomplete `[]` treated as unbounded):
  - **Pass 3a — exact/bounded overlaps:** **129 pairs** (119 MATCHING, 9 FUNCTIONAL, 1 FAKEMATCH, 0 PC):
    - **R1-exact-rw (84 pairs — constant-offset direct store + direct read/store through two names):** e.g. `Camera_step_behind_player` (`Camera_work` +0x10/+0x4C vs `Camera_yaw[0]`/`Camera_follow_position_y[0]`), `Moji_cmd_BD_apply_shop_price` (`PL_WORK->fB0` vs `Player_life_max[0]`), `Game_restore_saved_work` (`D_800C1B10+0x64` vs `Stage_downtown_setup_request`/`75`), `Stg_talk_npc_wait_select*` (`pl->f184` vs `D_800B5334`), `St05_step_message_0B_camera` (`D_800C4C48[1]` vs `D_800C4C49`).
    - **R1-exact-call (16 pairs — direct store + overlapping callee argument through another name):** covers the 3 Pass 1 R1-high functions (`Camera_scene_step`, `Card_screen_step`, `St09_update_pacing_object`) plus `Cd_set_mix_volume` (`Sound_control+0x14` vs `Sound_cd_mix_left_to_left..57`), `Camera_step_behind_player` (`Camera_work+0x48` vs `Camera_follow_position`), `Debug_menu_step` (`Debug_menu_work` vs `Debug_menu_pad_edges`/`held`), and `St05_init_scaled_model_on_signal` (`D_80137FA0` vs `D_80137FA4`/`FA8`).
    - **R2-dyn-rw (19 pairs — bounded dynamic index overlapping a sibling extern):** e.g. `Stg_glow_init` (`St02_glow_entries[offset]` vs `D_8010A644..64`), `St06_cue_spawn_and_set_entries_1_to_4` (`D_800BBAB0+idx` vs `D_800BBAB2+idx`).
    - **R2-call-call (10 pairs — non-`const` call arg + overlapping load/call through another name):** e.g. `Game_spawn_state`, `Debug_menu_step`, `St05_step_paprika_camera_hold`.
  - **Pass 3b — unbounded dynamic-index proximity (`R3-unbounded`):** **316 pairs** (256 MATCHING, 43 FUNCTIONAL, 17 FAKEMATCH, 0 PC) where a dynamically indexed incomplete `extern T G[]` lies within `+0x1000` B below another extern in the same function (mostly unrelated adjacent globals such as double-buffered `DR_MODE D_80098A10[buf]` near `D_80098A70`, statically unbounded because `[]` has no declared upper bound).

### `gcc-12` / `gcc-13` sample and farm coverage
Exact compile commands, per-function `objdump -dr` diffs, `Camera_scene_reset` full disassemblies, and the standalone decl-vs-decl probe are saved in `.team/m7-pcbounds1fix-r1-objdump.txt`.
- **Objdump diff at PC game flags (`gcc-12` 12.5.0 vs `gcc-13` 13.4.0):**
  - `Camera_scene_step`, `Card_screen_step`, `St09_update_pacing_object`, `St0a_setup_area_locks` (Pass 1 / Pass 3 `R1-exact-call`) and `Moji_cmd_BD_apply_shop_price`, `Game_restore_saved_work` (Pass 3 `R1-exact-rw`): **no reordering** between `gcc-12` and `gcc-13` (`Card_screen_step`, `St09_update_pacing_object`, `St0a_setup_area_locks`, `Moji_cmd_BD_apply_shop_price`, and `Game_restore_saved_work` are instruction-for-instruction identical).
  - `Camera_scene_reset` (`D_8009A598 - 15`, Pass 2): **reordered** between `gcc-12` and `gcc-13` (`gcc-13` hoists `movl $0, Camera_player_speed` before the four `movups %xmm0, D_8009A598 - 0x40..-0x10` stores; benign here because `0x80098694` does not overlap `0x8009A55C..0x8009A59B`). This reordering is **decl-vs-decl disambiguation** (two distinct extern symbols `Camera_player_speed` vs `D_8009A598`), not specific to negative offsets.
- **Functests on `gcc-12` and `gcc-13`:** all three sites with functests (`Camera_scene_step` 380,135 checks, `Camera_scene_reset` 15 checks, `Backdrop_draw_layers` 2,416 checks) **PASS** on both `gcc-12` and `gcc-13`.
- **Farm compiler coverage:** `make pc-test-farm` builds locally with host `gcc` (15.2.0) and only farms out test execution; lane-tip farmtests (`tools/pc/pc_farm_build.py --where any`) build once on whichever single farm node picks up the job (logging `gcc farm X.Y (NODE), here A.B`), so neither covers both `gcc-12` and `gcc-13` on every run.

### Lint rule (`extern-bounds`, applied in `m7-pcbounds2 r1`)
The AST rule `extern-bounds` is active in `tools/pc/pc_check.py` (`make pc-check`), reusing each unit's `m2c_pycparser` AST and `UnitTypes` and acknowledged in `config/pc_lint_acknowledged.yaml` (key `G` for Pass 1/2, `G1+G2` for Pass 3a, with risk class `R1`/`R2`/`R3`/`P2` in the note). It flags, in `src/main` and `src/ovl` (excluding `PS1_A`/`ps1_from_host`/`ps1_to_host` while no LTO, `PS1_SET_BYTE_PAIR` 0-offset byte stores on PC, and 1-byte `CdControl*`/`Cd_control_b_retry` mode args):
1. **Complete-type `extern` OOB (Pass 1):** any expression deriving a pointer from complete-type `extern` `G` (declared size `S`) that casts `(T *)&G` / `(T *)G` with `sizeof(T) > S`, forms an offset `< 0` or `> S` (or dereferences at `>= S`), indexes/steps a scalar `extern` dynamically, or passes `&G` (scalar) to a callee whose parameter pointee is larger than `S`, untyped `u8 *`/`void *`, or an indirect function-pointer call (`PS1_FN`, where the callee body is unknown). Baseline: **47 sites** (45 from `m7-pcbounds1fix` + 2 `R3-low` indirect calls in `src/ovl/st0f/area_spawns_and_near_actors.c:114, 117` passing `&D_800989F8` to `StgArgFnR`/`StgArgFn`, whose handler `St0f_spawn_list_early_set_FF_4D24_0` casts `s32 *` to `StgRec *` and reads `rec->f04`).
2. **Incomplete-array negative offset (Pass 2):** any negative constant offset (`< 0`) or decrement-from-0 (`--`/`-=`) on an incomplete-array `extern T G[]`. Baseline: **11 sites**.
3. **Decl-vs-decl overlapping ranges (Pass 3a):** any pair of distinct `extern` names (`G1 != G2`) accessed in the same function whose resolved PS1-address byte ranges (constant offset + access width, bounded fixed-array range, or call-arg reach) intersect and where at least one access is a store or non-`const` call argument. Baseline: **129 pairs** (Pass 3b `R3-unbounded` dynamic-index proximity pairs stay census-only to avoid noise from unrelated adjacent globals).
- **Total acknowledged baseline:** **187 sites/pairs** (47 + 11 + 129, across 60 files; 0 new sites allowed without acknowledgement; runtime caller-pointer overlaps such as `func_8002C8CC` remain outside static detection and rely on the unsized `[]` view or `PS1_P` pattern and `gcc-12`/`gcc-13` testing).
- **Fix candidates for a later task (not fixed here):** the **R1** and **R2** sites in `config/pc_lint_acknowledged.yaml` — Pass 1 R1-high (3: `Camera_scene_step`, `Card_screen_step`, `St09_update_pacing_object`) and R2-medium (1: `St0a_setup_area_locks`), Pass 2 P2/R2-neg (11 across 8 `src/main` functions), and Pass 3a R1-exact-rw (84), R1-exact-call (16), R2-dyn-rw (19), R2-call-call (10).

### Drops last longer

The option `game.long_drops` (Game page, "Drops last longer"; `src/pc/features/long_drops.c`; the user, 2026-12-24). On for a player
who has not chosen (`--play`, the launcher, no arguments), off in a developer run, which stays the unchanged game.

**What a drop is.** A refractor shard or a life cube is a kind 0x87 record of the 64-record effect pool (`Pool_class80_records`, 0x48
bytes each), made only by `Stage_pickup_spray` (`src/main/stage_fx.c`; its callers `Stage_pickup_drop_first` and `_row` are called from
104 places in 49 files: main, 14 overlays and the PC runtime). Its states are the eight handlers of `Stage_pickup_handlers`: start, move
(fall and bounce), wait (lying), blink, free, and three for being taken by the player. A drop that has come to rest waits 0x96 = 150
passes, blinks 0x1E + (rand() & 7) = 30 to 37 passes, one flip a pass, and is freed: 5.0 s and 1.0 to 1.2 s at 30 passes a second.

**What makes a drop vanish**, and what the option does there:

| Place | What it does | With the option on |
|---|---|---|
| `Stage_pickup_free` (state 4), after the wait and the blink | frees the record | the wait runs twice (300 passes) and the blink starts at twice its number (60 to 74) |
| `Stage_pickup_take_end` (state 7) | the player took it | unchanged |
| `Stage_pickup_spray`, a type roll of 5 or more | the piece is never made | unchanged |
| `Pool_reset_actor_pools` (`actor_math.c`; an area change, a new game, game over), st07's attract demo and st05's intro | empty the whole pool | unchanged |
| `Pool_take_small_effect` with all 64 records in use | the new piece is left out | a drop past its original time gives way (below) |

The vacuum arm (`shl_07/attract_effect.c`) pulls drops in but ends none. Not drops, and unchanged: the life stations
(`Player_change_life`), shop and quest awards (`Game_zenny_add`), chests, holes and quest items, which are actors of other pools.

**How.** The countdown is one byte (the record's +0xB), so 300 does not fit. Four `PC_HOOK()` lines in `stage_fx.c` (the PS1 build
drops them):
- `drop_rest`, where `Stage_pickup_move` sets the countdown to 0x96: the slot's phase is set back to "first wait";
- `drop_drawn`, in `Stage_pickup_wait` right after the game has ended the wait and drawn the blink's number N with its one rand(), in
  the pass it always did: N is kept in the slot's side table and the drop is put back into its wait with 0x96 passes to go (150 + 150);
- `drop_wait`, at the entry of `Stage_pickup_wait`: in the last pass of the added wait (the byte is 1) the drop is made a blinking
  one with N again, before the game's step, which then finds nothing to end: no second rand(). This holds whatever the option says
  by then: the added wait ends as it began;
- `drop_blink`, at the entry of `Stage_pickup_blink`: the first time after an added wait, N (30 to 37) is doubled.

The phase and N are one byte each per pool slot, kept outside game memory. The fall, bounce, spin, blink rhythm, pick-up reach, amounts,
sounds and the number of drops are the game's. rand() is called once per drop, in the same pass and at the same place in the row of
random numbers as with the option off, so every later random number of the game (another spray's angle, pieces and speeds, an enemy's
choice) is the one it would be without the option. (Until m7-longdrops20afix1 the draw came 150 passes late and every later random
number moved.)

**The twin rule.** With the same input, the state lines (place, life, mode, windows, the rand() count) are the same with the option on
as with it off on every pass until the player picks up a drop that the original had lost, or a drop gives way (a full pool, below):
from there the player has gained something and the runs part. Game memory is the same before the first pass that ends a drop's
original wait of 150; from that pass it differs in the records of the drops that lie on, and in nothing else until the rule ends. One
thing follows from the records and is named here: when two drops end their original wait in the same pass, which of them gets which of
the two numbers goes by their slots, and a new drop's slot can differ once a drop the original had lost still holds one; the count and
the place in the row do not change. The option switched while a drop lies counts for each step the drop has not yet reached: switched
on during the first wait, the drop gets the long time; switched off during the added wait, that wait ends as begun and the blink is
the original's (switched on again before its end, the long one); switched on after the original wait's end, nothing more happens to
that drop.

**A full pool.** The pool is shared with shot effects, sparks and explosions. `Pool_take_small_effect` returns 0 when all 64 records
are in use and the caller leaves its piece out: nothing is replaced. The original fills the pool by itself (the recorded attack route,
option off: 135 takes got nothing). So that nothing new goes missing because old drops lie longer, a fourth hook `drop_give_way` sits
where the take would return 0: the drop whose original time is over and who has the least time left (a blinking one before a lying one,
the longest lying first) is freed on the spot and its slot handed out, its head set as a take sets it. The original time counts as
over 150 + 30 passes after the drop came to rest, the shortest blink there is: with a longer one a slot the original had free again
would be kept. So a slot is in use with the option on only if it is in use, or could be for up to 7 passes more, without it; a drop
younger than that stays, as it would without the option. A drop in its added time gives way whatever the option says at that moment:
switching the option off while drops lie does not shorten the time they have left, so they must not keep a slot from anything either.

**Time standing still.** START open and the save screen do not run the drop handlers: a drop's countdown stands, with the option on
as with it off, and goes on where it was when the menu closes. A text that stops play holds the drops in the same way, a choice (Yes /
No) and a text over a list held open included; a caption shown while play goes on leaves them counting. An area change empties the pool: no drop of the old area is there afterwards, and the drops of
the new area get the full time. A scripted scene decides for itself, as in the original: in the recorded routes the drops lying
when a scene begins count on through some scenes (at most 80 passes there) and stand through others (90 passes at the main gate), and
every such scene ends with the pool emptied; with the option switched on at the scene's first pass their second wait begins inside the
scene and counts one pass at a time (`long_drops_game.py survey DIR scene`).

**Measured** (the release check's 373 recorded routes with a trace each, revision d97a968b9b). Option off: 5099 drops in 141 routes,
4639 of them ran out their time, each after 150 passes and its own 30 to 37; at most 27 drops lay at once (the Clozer boss); the pool
was full at some pass in 46 routes (8121 takes got nothing): the original runs out of records by itself, mostly without any drop
lying. Option on from the start, at that revision (the draw still came 150 passes late there): the routes left their recorded path at
the first drop, 133 of 373 milestones were still reached; 717 drops ran out their time, each after 300 passes and twice its countdown;
no drop had to give way. Since m7-longdrops20afix1 a route with the option on leaves its path only where the recording picks up, or
walks through, a drop the original had lost. The test that
fills the pool on purpose (a spray every 16 passes beside the standing player while the route's own effects go on): with the option
off 788 takes got nothing, with it on 781, 111 drops gave way after 183 passes or more, and in no pass did a take get nothing while a
drop past its original time was kept.

**Kinds and sizes.** The spray's type table (`Stage_pickup_spray_type_rows`) holds two kinds (refractor shard, life cube) in the sizes
0 to 3 in its rows 0 to 15 and also size 4 in rows 16 to 31. The hooks read neither: every kind and size gets the same passes.

**Why drops seemed quicker (measured, nothing changed for it).** The guess was that the console spent 3 or more vblanks on a pass in
busy fights, so that 150 passes lasted longer there. `tools/pc/pass_rate.py` on the three PCSX-Redux probe logs we have (the routes
"door", "gauge" and "won"; passes against the emulator's vblank count, in windows of 180 passes, a drop's whole life) gives a median of
2.000 vblanks a pass in all three; of 339 timed windows one is above 2.25: 2.778 in the boss arena of stage 26 (a drop's 180 passes
take 8.3 s there, not 6.0), the next 2.111. PCSX-Redux is an emulator, not the console: it does not model how long the CPU and GPU
really took, so these logs can show only the slowdown the game's own frame limiter decides, and they do not confirm the guess for
ordinary fights. The PC build holds 2 vblanks a pass everywhere (`--drop-trace` lines carry the vblank count; `drop_trace.py` prints
vblanks a pass for each drop that ran out its time).

**Developer tools.** `pc_game --drop-trace FILE` and `tools/pc/drop_trace.py` (each drop's passes lying, blinking and standing still,
and how it ended: timeout, taken, gave, cut, open; the pool's highest use; how often it was full and a drop gave way);
`PC_DROP_TRACE_DIR` (a trace per run, for a survey of every recorded route); `pc_game --drop-spray PASS:SPEC[:DX]` (the game's own
spray at a pass, for tests); `pc_game --drop-switch PASS:on|off` (the option changed at a pass, as a player changes it while playing:
a recorded route runs as recorded up to that pass) and `PC_DROP_SWITCH_SCENE=1` (switched on at the first pass in which a scene runs
while a drop lies). Tests: `tests/test_long_drops.py` (the game's handlers with the option off and on, planted faults),
`tests/long_drops_game.py` (the real game: every kind and size, off = the unchanged program, twin runs with random input, a full pool,
START, the save screen, an area change, a text box, a choice and a text over a list held open, the option switched while drops lie and
switched off before a full pool, a slot used again, a player's start, each with planted faults; `survey` over the traces of a release
check; `windows` lists where a route shows a question or two windows, `cases NAME...` runs named cases only).

### Fast loading

`pc_game --fast-loading` is shorthand for `--option game.fast_loading=on` (on by default for a player, off in a developer run).
**Fast loading** — Spend less time waiting for areas to load.

The game thread samples the setting when it first sees stage entry or area
spawn (states 1 and 2). A change through the option table takes effect
on the next transition. The title stage keeps its normal timing. During a
load the CPU and seek switches use the `--cd-timing off` settings. The next
state restores the previous switches. This preserves the separate developer
switch for comparisons.

The drive still delivers every sector. The window pumps events but skips
conversion, presentation and pacing during queued reads with no picture
fade, mixer fade, playing area sequence or observed XA stream in that load.
Frame dumps, WAV capture and the virtual clock continue. During an unpaced interval
the live output replaces only consumed frames, fading the old tail over 256 frames
and fading in the resumed audio without building up a queue. The speedup comes from avoiding
the real-time presentation wait, so headless pass counts alone cannot
measure it. Scripts keyed to absolute passes can move when CPU timing changes.
