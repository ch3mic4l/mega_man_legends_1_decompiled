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
make pc         # configure_pc.py -> build/pc/build.ninja, then `nice -n 19 ninja -j12` (SDL3 first time: minutes)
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
libgpu/libcd/otmap probes are left out: they need `make redux` (30-60 min of build). The cost is the first SDL3 build (minutes, 12 jobs). Parallelism is capped at 12 jobs (`tools/pc/jobs.py`) under `nice -n 19` on
purpose: a big parallel build once froze this machine (31 GiB of RAM then, so the cap was 3; 12 since the machine has 62 GiB, 2026-10-09). `ninja -f build/pc/build.ninja libs` builds the archives and the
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
| 1 | A TIM-textured polygon from an ordering table built with the PC libgpu macros, drawn through `gpu_classic` → `gpu_soft`; VRAM equals a Redux reference | `make pc-test` (the `pc_gpusoft` run): `pc-gpusoft: PASS (5061 checks)`, hash `0x4dd49c95`, 0, 6 s. `make pc-vram`: `pc-vram: 98 scenes, 44 match, 54 acknowledged, 0 unexpected (Redux 6a5223a1 -interpreter -softgpu)`, 0, 59 s | The exit scene (`test_tim_scene`, "Software GPU"): a `POLY_FT4` from `setPolyFT4`/`setXY4`/`setUV4`/`getTPage`/`getClut`, a `TILE` and a `DR_MODE` linked with `addPrim` into a `ClearOTagR` table, `DrawOTag`, every pixel of the 80 × 64 area hand-derived; run once with table, primitives and TIM in `ps1ram` and once in `PRIM_BUF` buffers: equal VRAM hashes. Redux replays the same GP0/GP1 words and `ot-scene` and `tim-scene` are both `MATCH` | The TIM is synthetic (built in the test), not a disc texture. Redux is fed the **GP0 word stream through its ports**, not the linked list: it proves the rasterizer, not the OT walk (that is the hand-derived pixels and `pc_gputest`; the original `DrawOTag`/DMA is measured separately, "libgpu HLE"). 54 of 98 scenes are ACK, not MATCH: **35** because Redux contradicts a stated psx-spx rule (R1, R2, R3, R5, R7, R8, R11, R12, R13: fill and transfer wrap and size masks, mask on transfers, line and textured dither, line end pixels, rectangle flips; `config/pc_vram_acknowledged.yaml` gives each psx-spx statement) and **19** (R9, two with R10) because the copied 16.16 gradient fit is inexact: one 5-bit step or one texel off at ties, 2,543 pixels in all, **a deviation of ours with no psx-spx reason** (psx-spx gives no algorithm; the rule is copied from Redux where psx-spx is silent: `docs/pc-redux.md`, "What was applied"). Neither renderer is hardware |
| 2 | GTE results equal PCSX-Redux vectors | `make pc-gte`: `pc-gte: 60001 vectors, 58201 match, 1800 acknowledged, 0 unexpected (Redux 6a5223a1 -interpreter)`, 0, 43 s | All 64 registers before and after, and what each operation returns, over 11.7 million operations: every documented command with sf/lm, all 256 MVMVA words, the 28 command words the game uses, boundary-biased inputs, register round trips, FIFOs, FLAG | One class is acknowledged (1800 vectors, "UNNAMED op:cmd"): for the 42 unnamed command numbers Redux raises a ReservedInstruction exception and the PC GTE does nothing (all registers agree); psx-spx is silent, so the reason is "the game uses none of them" (measured: 28 words, 262 sites), not a statement. Equal to Redux is not equal to hardware. No game function drives the GTE yet |
| 3 | `ROCK_NEO.EXE` read by LBA, SHA-1 right, copied into `ps1ram`, two `D_` symbols read the expected bytes | `make pc-cd`: `pc-cd: PASS (2 image(s), ROCK_NEO.EXE at LBA 172, SHA-1 per config/disc.us.yaml, 2 symbols, wrong LBA and wrong SHA-1 fail)`, 0, 2 s | The EXE found through the ISO 9660 directory and read with the game's own libcd call pattern over the drive model, on the original and on the rebuilt image; its 823,296-byte text segment at `ps1ram+0x10000`; two symbols reached through `syms.ld` equal bytes taken from the extracted EXE at run time; the two negative runs fail | The CD model is psx-spx-first with seven kept differences from Redux ("CD layer", "Assumptions"); no game code runs on it yet. Nothing here reads a stage overlay or a second EXE |
| 4 | An XA file decoded by the C decoder equals the Python reference; a human listen | `make pc-xa`: `pc-xa: PASS (2 image(s), XA1812E.XA at LBA 52979 (672 sectors), 40 streams, 1975680 samples sample-exact equal, a wrong filter and a history reset make the comparison fail)`, 0, 6 s (40 = 20 streams on each of the two images) | Every (file, channel) of `XA1812E.XA`, through the CD layer driven like the game, equals `xa_ref.py` sample for sample; two negative references differ in every stream | The reference is our own second reading of psx-spx (the same project, not Redux: Lua cannot capture the SPU's input). **The human listen passed (user check 1, 2026-10-17):** all 20 WAVs of `disks-us-MML` played with `paplay` on the user's headset, clear, at normal pitch and speed, no crackle, hiss bursts or clicks; and the streams through `pc_xaplay --listen` (the CD layer, the decoder, CdMix and SDL3) each printed PASS and sounded as good. CdMix, timing against the frame clock and the other XA files are not covered |
| 5 | The pad read through `pad.c` into the PS1-layout buffer | `make pc-test`: `pc-padtest: PASS (351 checks; synthetic image of 60 sectors)`, `pc-padinput: PASS (410 checks; SDL 3, dummy video driver, virtual gamepad)`, 0, with the rest of `make pc-test` | Every pad bit, the measured buffer bytes, buffer lengths, vblank timing, SDL key events and a virtual gamepad into port 1's four bytes, chords, dead zone, unplug, multi-pad OR | The buffers the tests pass to `InitPAD` are the test's own host arrays, **not `ps1ram` objects** (a game `D_` buffer is a host address through `syms.ld`, so the call is the same, but this is not exercised). The pad bytes are 4-byte data, with no pointers, so "PS1 layout" is the byte values only. **The real-input check passed (user check 2, 2026-10-17):** `pc_padinput --interactive --timeout 300` on X11 with 1 gamepad open; the user pressed all 16 buttons on the keyboard and on the controller (one pass each; both registered), each set exactly its own bit (`b2`: SELECT 0, START 3, UP 4, RIGHT 5, DOWN 6, LEFT 7; `b3`: L2 0, R2 1, L1 2, R1 3, TRIANGLE 4, CIRCLE 5, CROSS 6, SQUARE 7), ID bytes `00 41`, every release back to `FF FF`. Chords were not pressed in that run (the headless test covers them). Analog and DualShock modes are out of scope |
| 6 | One stage archive's chunks loaded verbatim; the C walk with `PS1_P` over IDX/EBD visits the same nodes as the Python reference | `make pc-data`: `pc-data: PASS (2 image(s), ST02.BIN, 157 archives / 173 walks with --all (all-fnv1a32 0x5F5FB992) and all 205 archives / 388 walks with all seven walks ...)`, 0, 9 s | `ST02.BIN` (IDX, EBD, HED, STG, MDT) and all 205 archives, from both images through the CD HLE; all 568 type-0 chunks across the 205 archives equal the extracted archive (kind, address, size, SHA-1) and sit in `ps1ram` at their load addresses (the other chunk types are stepped over: their loading and dispatch, e.g. to the GPU or SPU, are outside this test's evidence; "The loader" below); the C walks (seven formats, every pointer followed with `PS1_P` over `include/stagedata.h` records) equal `datawalk.py` line for line (counts and checksums); planted bad pointers, a wrong translation and a wrong checksum are caught | The Python and the C walks are one author's reading of the formats: equal node sets are a reproduction contract, not proof that a visited word is a pointer ("The walk tool and the checksum"). No game function consumes the data through `PS1_P` yet; R4 (callbacks in disc data) is open; the formats beyond the seven walks are not walked ("Open (not blocking)") |
| 7 | `make pc-check` green on all `src/main`; `make check` still green | `make pc-check`: `pc-check: 58 files compile clean, lint: 9 sites acknowledged` (historical, M6; m7-a110: `lint: 3 sites acknowledged`), 0, 4 s; `make check`: `make check: shift census: 5,829 main-range reference site(s) in 90 object(s) all acknowledged (abs-sym 5,009, word 810, lui 9, jump 1)` after `all 251 files byte-identical`, the `-G` tripwire and the disc check, 0, 12 s | Every PC-built source compiles on the host as 64-bit with `-Werror` on pointer/int casts; the lint holds; the PS1 side is byte-identical | `pc-check` is `-fsyntax-only` (the real compile is `make pc`'s `libgame.a`, whose game objects are the 165 of main's 1,147 functions that are C so far); *historical (M6):* 9 acknowledged sites incl. 7 pointer-bearing `extern`s. **Now (m7-a110): 3 acknowledged sites** (`addr` 1, `otmask` 1, `extern-ptr` 1: only `D_80098A80` is left under `extern-ptr`). Six of the seven were not objects needing native definitions but PS1-layout address words (`Cd_cur_request`, `Cd_request_tail`, `D_80087670` (a code-address table), `D_800987A4`, `D_80098938`, `D_800AD15C`): an 8-byte host pointer over a 4-byte PS1 slot corrupted the neighbouring word (the cause of the phantom sound command that stopped the PC at `func_8001AC58`). They are now `u32` fields followed with `PS1_P` / `PS1_FN` and written with `PS1_A` / `PS1_FN_ADDR` (C1), byte-identical on the PS1 (`make check`); `config/pc_native_data.yaml` is still empty |
| 8 | The test programs and the game on the scripted path clean under ASan+UBSan | `make pc-san-test`: `pc-san: PASS (22 programs, 12 negative controls, ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1, disc checks ran, 107 s)`, 0, 110 s (m7-sangame r2; the M6 run was 14 programs, 11 controls, 28 s) | 12 controls (`pc_santest`): 11 each stop with their report, `none` must pass; every `make pc-test` program, the GTE replay (output equal to the normal build's), `pc-cd`/`pc-xa`/`pc-data`/`pc-gtelib` on the sanitized programs and `pc_game` through `game_run.py` (scratch card) on the scripted path (`--press cd:9+400 START --press cd:9+700 CROSS --frames 9000`: stop at `st00:func_80112568`, both presses down, no sanitizer text in output or log) are clean: 22 programs in all | Game code is checked only where the scripted path runs it: the user path (`... START` at `pass:4400`, 3 s more, same code up to the stage load) was run by hand, not in the test, and nothing past the first `pc_missing_*` stop runs, so every function behind it is unchecked until the stop moves. SDL3 is not instrumented; `ps1ram` is one array, so an overrun from one disc chunk into a neighbour inside it is not an ASan finding; UBSan `object-size` sees only the declared extent of a symbol ("Sanitizers") |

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

**Carried into M7** (none blocks the D4′ decision; each has its detail where it is described):
- **The CD fidelity rule.** The CD layer applies the same hybrid rule as the GPU and GTE (psx-spx first, Redux only where psx-spx is silent, seven differences kept and listed) by default and by no recorded ruling of its own; the user may want to confirm it ("CD layer", "Assumptions [A] that are left, and psx-spx rules kept against Redux").
- **GTE unnamed commands** are no-ops (Redux raises an exception); the game uses none of the 42 numbers, so this matters only if a future caller does ("GTE", `config/pc_gte_acknowledged.yaml`).
- **GPU R14 and R8.** R14 (vertex plus drawing offset wrapped to 11 bits) is copied from Redux where psx-spx is silent, R8 (a slanted line's last pixel at the area's right/bottom) keeps psx-spx against Redux; neither is confirmed on hardware (`docs/pc-redux.md`, "What Redux does", R8/R14), and R9's inexact fit is the same kind of open item.
- **D9, sound.** In the boot smoke the game calls 16 distinct libsnd/libspu entry points during boot, 21 by the title screen and the New Game menu and 23 by the first stage's opening (an Exec-breakpoint run on the rebuilt disc, 1,200 live frames); none has an HLE. Silent stubs are an unvalidated assumption, not a finding: some calls are result-bearing (`SsVabOpenHeadSticky`'s result is stored by `func_8001BB4C`, `SpuGetKeyStatus`'s is branched on by `func_8001A834`), so each consumer's contract must be read or probed first. Decided after the title boots (`docs/PLAN.md`).
- **R4, callbacks in disc data.** No typed field names a function entry; the other representations are not scanned and no consumer was read ("Callbacks and resident targets"). Callbacks that runtime code stores into main objects are open too.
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

`tools/pc/datawalk.py` (`docs/commands.md` row; `tests/test_datawalk.py` on synthetic chunks, including planted-value controls) loads an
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
`make pc-san-test` runs them (`tools/pc/san_test.py`; ~410 s after the build, measured 2026-10-17: `pc_functest` 354 s, its 234 functions at 12 processes at once; before m7-sanpar it was one serial process, measured on the same machine and sources at ~630 s for `pc_functest` (686 s for the whole `san_test.py`) and cut short by the first finding, so the functions after it went unchecked (a serial run to the end would take ~1,040 s: a separate figure, not the comparison); the rest ~56 s, the longest `pc_libgtetest` ~10 s and the GTE replay stream ~13 s; the sanitized tree builds in minutes after a header change, ~6 s when nothing changed).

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
- **Alignment is checked** (`-fno-sanitize=alignment` of r3 is not used): no program fires it today, game code included (`pc_game`, step 5). r3 expected m2c-style type-punning. When a PS1-layout access trips the check, that is a finding to look at (an unaligned access is an x86-only accident, a bug on nothing else);
  decide per finding, then, whether a layout fix or a narrow exemption is right.
- **`ps1ram` is not instrumented** (it has an explicit section attribute; measured: an overrun past its end is a plain SEGV, or lands in `.psxprim`, never an ASan
  report). An overrun inside the arena is caught only by `ps1_to_host`'s range checks, the walkers' own checks and the loader's.
- **The game objects are compiled instrumented and `pc_game` runs under them** (M7 task `m7-sangame`; step 5 below): game C is now checked at run time. The
  UBSan `object-size` check compares every access with the extent of the *declared* object, so a game file that declares a one-byte symbol and then
  reads or writes a record through a cast (m2c-style, `*(s32 *)&D_800C1B10`, `(FadeCtl *)&D_80098A68`) is reported even though the storage is `ps1ram` and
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
   cap cannot apply; measured instead, a sanitized child peaks at 40-65 MB resident (`func_8003430C` 65 MB, `func_80067174` 57 MB, `func_80051F08` 54 MB,
   `st05_func_80103B10` 50 MB, `func_80054E54` 40 MB: the five longest-running or largest), so 12 at once is under 1 GB and the CPU, not memory, is the limit
   (`--functest-jobs N` lowers it); (c) a child **fails on any sanitizer report in its output** (`functest_par.py --fail-on`, the pattern `SANITIZER_REPORT`; stderr is
   merged into the child's output) on top of functest_par's rules (exit 0, exactly one PASS line for one function with checks, no FAIL line); (d) the sanitized
   timings live in `build/pc-san/functest-times.json`, never in the normal build's file. A UBSan report halts one child, not the run, so the FAIL line is
   `pc-san: pc_functest [f1, f2] FAIL: ...` followed by every failing function's whole output. Measured 2026-10-17 on `c0eb7972`+4 header commits: 234 functions, 12
   at once, 354 s wall (the longest function, `func_800364B0`, 242 s; the children sum to 3,793 s); three functions fail (findings, not fixed by m7-sanpar):
   `support_func_801DA7DC` (`support/text.c:1434`, a misaligned `SupDB` access: mml-coder3), `st05_func_8010FE4C` (`src/pc/functest/st05_func_8010FE4C.c:126`, index 64
   out of bounds for `u32 [64]`) and `st05_func_801126CC` (`st05/text_80111F80.c:662`, index -2 out of bounds for `SVECTOR [11]`).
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
   test (same code up to the stage load, 3 s more).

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
the runner never has to kill a supervisor whose child it cannot reach. Chosen over a shorter caller-supplied grace (a signal during the 2 s cleanup would still
wait it out) and over the runner supervising the game's group directly (it would have to know the game's pid and `game_run.py`'s argument rules).
`tests/test_san_test.py` runs the real `run()` around the real `game_run.run()` around a game and a child that ignore SIGTERM, SIGINT and SIGHUP, the signal at the
start, in the middle and during a timeout cleanup: no survivor 1.5 s later, the runner ended by itself (143); it fails with the old `game_run.py`.

**Result (M6 task 12): no finding in any program.** The one thing the sanitizer tree changed was the compiler's `-Wclobbered` analysis of
`src/pc/cdcheck/cdcheck.c` (setjmp/longjmp): the setjmp part now lives in a helper with `volatile` locals. `-Wextra` already contains `-Wclobbered`
and the runtime and the programs build with `-Wall -Wextra -Werror`, so the normal build needs nothing added; the sanitizer tree is the stricter detector.

**Result (M7 `m7-sangame`): the game under the sanitizers, two findings in two files, one defect class.** `build/pc-san/pc_game` stopped at once on UBSan's
`object-size` check at `game_800155A4.c:121`; after that one was fixed a scratch tree with `-fsanitize-recover=undefined` (one run lists every site on
the path) showed the rest: 23 sites, all in one function, `func_80017ED0`. Nothing from ASan, nothing else on either path.
- `src/main/game_800155A4.c:121` `func_800155A4`: `*(s32 *)state = 0;` with `state = &D_800C1B10` declared `s8` ("store to address ... with insufficient space for an
  object of type 's8'"). Cause: the file declared Game_work's first byte only while a `GameRec` of 0x210 bytes is
  its own type (a declaration too small; class (c)). Fix: `extern GameRec D_800C1B10;`, `state->state`; `func_800155A4` and `func_80016BF4` (which reads the byte as `D_800C1B10.state`) still MATCH.
- `src/main/game_80017618.c:409-437` `func_80017ED0` (the fade task, FUNCTIONAL, 23 sites): `(FadeCtl *)&D_80098A68` with `D_80098A68` declared `s8`, and the same
  bytes also reached as `D_80098A69` (+1), `D_80098A72` (hA) and `D_80098A76` (hE). Same class. Fix: `FadeCtl` moved up and declared as the symbol's type
  (`extern FadeCtl D_80098A68;`, its first byte `kind`), the fade task uses `c->mode`/`c->hA`/`c->hE` for those (one object instead of overlapping
  declarations); `func_80017E94` (matching) reads `D_80098A68.kind` and still MATCHes.
After both, the sanitized game ends where the normal one does on both paths (`st00:func_80112568` today), with no report. Findings of this kind will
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

`.venv/bin/python tools/pc/redux_otmap.py [--frames N] [--timeout S] [--out DIR]` (needs `make disc` and `make redux`; `docs/commands.md`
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
| `Game_over_draw` | 1 | `D_80098934` + `0x78` | small OT entry 2 |
| `func_80016E90` | 2 | `D_80098934` + `0x74` | small OT entry 1 |
| `func_800627D8`, `func_80062880` | 1 + 1 | `D_80098934` + `0x78` | small OT entry 2 |

(Small-OT entry *i* is at display state + `0x70` + 4*i*.) Measured: the library `AddPrim` was met only in the MENU and STAGE phases
(48 + 10 and 170 calls), none in LIVE: the stage code links with open-coded math. **`ClearOTagR`, all 7 sites:** `func_80011C90`
(the frame loop) clears the small OT (`D_80098934` + `0x70`, n = 8), the big OT (`0x800A4D40` + (scratch byte << 14), n = 4096) and both
512-entry tables (`0x8009BF88` and `0x8009AE48` + (scratch byte << 11), n = 512); `func_8001246C` (the alternate loop) the small and
big OT; `Game_buf_reset` a small OT passed in `a0` (+ `0x70`, n = 8). **`DrawOTag`:** `func_80011C90` and `func_8001246C`, both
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
| Small OT 8 entries, LOGO | `D_8005B5A8` (`.bss`, two states of `0x90` = `0x120`) | 8 | forward (`ClearOTag(buf + 0x70, 8)`) | double | `Logo_main`, `Logo_buf_reset` | `DrawOTag(buf + 0x70)`; LOGO links its polygons into entry 0 | [S] |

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

Mode 1 is entered for some frames of a stage (set by `func_800180D4` / `Load_screen_begin_step`, cleared by `func_800182D4` [S]; 57 of the 594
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
  `func_80053B40`, `func_8005ACA8`, `func_8005B5D8`, `func_8005D298`, `func_8005D39C`, `func_8005E144`, `Map_backdrop_draw`,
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
round 3a ("Comparing with PCSX-Redux", now `docs/pc-redux.md`) compares VRAM with PCSX-Redux on synthetic scenes, and task pcfid applies the user's
"hybrid" ruling of 2026-10-02 to the result (`docs/pc-redux.md`, "What was applied"). Written from psx-spx (the GPU pages: rendering attributes,
polygon/line/rectangle commands, memory transfer commands, other commands, display control, status register, versions,
texture caching, and the CDROM file formats page for the TIM layout); psx-spx gives no rasterizer arithmetic, so where it is
silent `gpu_soft` copies the behaviour PCSX-Redux was measured to have (the R items of `docs/pc-redux.md`, "What Redux does", marked **R4, R6, R9, R10, R14** in the code and the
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
rebuilds the replay program itself before it judges (`nice -n 19 ninja -j12 build/pc/pc_gtetest` through `build/pc/build.ninja`, which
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
`pc_game --press MOMENT BUTTON[+BUTTON...][,HOLD]` (repeatable, up to 200,000 presses in all, `pc_pad_script_add`; the bound was 32 until `m7-jevpc`; `src/pc/runtime/pad_script.{c,h}`) names the moment like `--dump-at` does (`pass:P` or `cd:N+K`, "Same-moment frames"),
the buttons by name (`SELECT START UP RIGHT DOWN LEFT L1 L2 R1 R2 TRIANGLE CIRCLE CROSS SQUARE`, joined by `+` for a chord) and a hold in **passes of the frame loop** (default 6, 1..1,000,000).
At the loop top that is the moment the mask goes into the pad core (`pc_pad_set_mask`, the path the SDL keyboard feeds; the core hands it to the game at the next vblank, in the wait of that pass);
HOLD tops later it is cleared. Presses may overlap (ORed) and each fires once; one whose moment was passed over never fires. The observer is a second slot in `hooks.c`
(`pc_hooks_set_input_observer`, called before the dump observer at the same top), so presses and dumps share a run. Every change of the mask prints
`pc_game: pad mask 0x.... (press|release) at pass=.. cd=.. since=.. vblank=.. stage=.. window=..`; `--trace-state` prints `pc_game: state at ...` whenever `Game_stage` or the stage window's word
changes (the run to a menu). Each press also prints its own events, `pc_game: press K MOMENT BUTTONS down|up at pass=.. cd=.. since=.. vblank=.. stage=.. window=..` (K = the press's
number in the order of the program's arguments, so a press given after `--` to `game_run.py` is numbered before its own `--press` pairs; `pc_pad_script_events`): the observations the Redux comparison checks, below. MOMENT and BUTTONS are **rendered from the parsed press**, not kept from the text given: the buttons in the order of the list above, each once (`redux_frame.load_presses` normalises the moments file's `button` the same way, so both sides print one text), so no chord is refused for its length (all 14 buttons are 72 characters). `--press` is refused with `--window` (the SDL input owns the mask there).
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
a loud failure. `UnDeliverEvent(class, spec)` (T3 of `docs/pc-card.md`) is the opposite: every *ready* flag-mode event of that class and spec becomes busy again (psx-spx: "undelivers all events that are enabled/ready, and that have mode=2000h, and that have the specified class and spec values"; no return value is documented), a busy, disabled, closed or callback-mode one is left; the card HLE makes these calls itself, through the vector for the software class and as `pc_kernel_undeliver_internal` (the same routine) for the hardware class ("T3: operation model and HLE"). `DeliverEvent(class, spec)` reaches every *busy* event of that class and spec: in callback mode (`0x1000`) the function is called if there is one and the event stays busy (a callback event is never ready; with a NULL function nothing happens); in flag mode (`0x2000`) it becomes ready; another mode value does nothing [A]. A disabled or ready event is left as it is. [A: the game does not exercise delivery before the memory-card screens.] With libspu stubbed nothing but the card HLE delivers, and on the boot rung the only delivery is `_bu_init`'s (the C boot function `Card_init` calls `InitCARD`,
`StartCARD` and `_bu_init`, which leave HW TIMEOUT or HW IOE ready in this table); no boot-rung code tests an event, so every `TestEvent` the game makes there returns 0 and the exception callback never runs: exactly what the boot rung needs. The memory-card HLE (`libcard.c`, T3) calls `DeliverEvent` and `UnDeliverEvent` inside each card call, at the tick of the call (instant timing: the clock is not moved and `TestEvent` needs no clock movement); the class/spec values are measured by `redux_libcard.py` ("Memory card", "Measured record").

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

Moved to [`docs/pc-card.md`](pc-card.md) (the whole section, unchanged, with its subsections: the survey, the tool, the
measured record, "Measured record, T1" and "T1 r2", "T2: image core", "T3: operation model and BIOS-call HLE", "T4: host
side", "T5: replay check", "What this settles of \"Kernel and events\"").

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
| `InitCARD(pad_enable)`, `StartCARD`, `_bu_init` | the card HLE (T3) | moved to `src/pc/psyq/libcard.c` with the measured returns (0 then 1, 1, 0) and the events `_bu_init` leaves (`docs/pc-card.md`, "Memory card", "T3: operation model and HLE"); the one call site (`src/main/game_80064060.c`, boot) ignores the results [R], and on the boot rung with the fresh in-memory card of `pc_game` nothing waits for them |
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
| `SquareRoot0(x)` | real: for `x >= 0`: the table-free integer root the original computes through `LZCR` (`n = LZCR`, `e = n & ~1`, `y = x << e`, the root of `(y >> 24) << 18` shifted by `3 - e/2`); **it leaves `LZCS = x` and `LZCR` changed** as the original does. Not exact (`SquareRoot0(1000000) = 999`) | [M] 659 cases. **Negative `x`: [A]**, the original reads outside its table (`INT_MIN` gave 31952, not a function of the top byte) and the PC stops with `ps1_fatal` (tested in a child process for `-1` and `INT_MIN`); the game passes sums of squares |
| `ratan2(y, x)` | real: a 1,025-entry table **computed on first use** in `libgte.c` (no array of the library's results is kept in the repository: `docs/legal.md`; `floor(atan((i + 0.367) / 1024) * 2048 / pi + 0.505)`, a formula that reproduces every measured entry with the value nearest an integer 0.0005 away; the libm of another host could differ in principle, so the plan keeps the exhaustive comparison), index `floor(min * 1024 / max)` (from `min >= 2^21`, where `min << 10` stops fitting 32 bits: `min / (max >> 10)`, [M] 6,612 cases, 24 tell the rules apart) on the 32-bit absolute values (`INT_MIN` stays negative as in the original, measured on 16 combinations), then the octant and quadrant folds; no GTE register touched. **`max == 0`** (all [M], the game's library in PCSX-Redux (BIOS not recorded), not a console; the mechanism inside the library is not known): `(0, 0)` returns 0, seen passively in the game's own calls at the title scene (every frame while the camera stands still; no exception raised) and actively by the probe stub calling the EXE's library; `(0, INT_MIN)` and `(INT_MIN, 0)` did not return in the probe stub (the runs timed out), and the PC aborts with `ps1_fatal` | [M] the default plan's cases incl. **every** `(i, 1024)`, `i = 0..1024` (the whole table, so a host whose libm rounds differently fails `make pc-gtemat`; `tests/test_redux_gtemat.py` checks the plan reaches all 1,025 ratios) and the 2^18..2^25 range; `(0, 0)` is a plan case, the `INT_MIN` stop is tested natively (child process) |
| `catan(x)` | real: **a CORDIC loop over a table the library reads**: twelve 32-bit words at the data symbol `D_80092B64` (atan(2^-i) in 4096ths of a turn; ten are used), found by a Read breakpoint over main's data section while the probe stub called the function. **The HLE reads the words from `ps1ram` at run time**, as `rsin`/`rcos` read `D_80092348`; the repository holds no copy of them (`docs/legal.md`); `pc_game` has the EXE's data in place, the native tests write a synthetic table there. The loop was fitted to the results (the library's code was not read). The vector `(X, Y) = (4096, x)` is turned for ten steps `i = 0..9`: `Y >= 0` (zero included): `X += Y >> i`, `Y -= X >> i`, angle `+= table[i]`; else the other way round (`X -= Y >> i`, `Y += X >> i`, angle `-= table[i]`); wrapping 32-bit arithmetic, arithmetic shifts. The result is a sum of ten signed table entries (so within +-1133 with the library's table, the sum of its ten entries), a large `\|x\|` saturates and a huge one gives whatever the wrapped `X`/`Y` give; not odd-symmetric. **No GTE register is touched** | [M] 74,639 cases (`--count 300`): every 16-bit input `-0x8000..0x7FFF`, the 32-bit extremes and their neighbours, powers of two with a small factor, 9,000 random values of every bit length; return and all 64 registers equal Redux's (the real table is in the booted EXE). Native: hand-traced rows on a made-up table, properties on a formula table (`pc_libgtetest`) |
| `ccos(a)` | real: the library's second cosine, a coarse one (`rcos` is the exact table): within 122 of `4096 cos(a)`, `ccos(0) = 4095`, `ccos(2048) = -4095`. The angle is made non-negative (`\|a\|` in 32 bits, so `INT_MIN` stays at 2^31) and cut to 12 bits, `s`; quadrant `q = s >> 10`, `l = s & 1023`: `q = 0`: `C(l)`, 1: `-C(1023 - l)`, 2: `-C(l)`, 3: `C(1023 - l)`; `C(z)` is six CORDIC steps from `(X, Y) = (2487, 0)` (2487 = floor(4096 / the steps' gain), the gain being the product of `sqrt(1 + 2^(-2i))`, i = 0..5, 1.6468), over six words at the data symbol `D_80092B4C` that the HLE reads from `ps1ram` at run time like `catan`'s (none stored in the repository), each `z >= 0`: `X -= Y >> i`, `Y += X >> i`, `z -= table[i]`, else the other way round, then the leftover angle as a small rotation, `X - ((Y * z) >> 12)`. A negative angle is the mirror of the positive one, not the shifted one (`ccos(-a) = ccos(a)`, but `ccos(a - 4096) != ccos(a)` for most `a`). **No GTE register is touched** | [M] 15,302 cases: the angles `-4096..8191`, the 32-bit extremes, 3,000 random angles of every bit length; return and all 64 registers equal Redux's. Native: hand-traced rows on a made-up table, properties on a formula table |
| `OuterProduct0(v0, v1, v2)` | real: RT saved (control 0..4), RT = diag(v0) as the library lays it out (control 0, 2, 4 = the low halfwords of `v0`), IR1..IR3 = `v1`, `gte_op(0)`, `v2` = MAC1..3 as words (its fourth word is not written), RT restored; FLAG, IR, MAC are the command's | [M] 3,090 cases, all 64 registers |
| `SetRotMatrix(m)`, `SetTransMatrix(m)` | real: RT (control 0..4) = `m`'s nine halfwords in the packing above (`SetRotMatrix`); TR (control 5..7) = `m`'s translation words (`SetTransMatrix`); **nothing else is touched** (not the other matrix half, no data register, no FLAG) | [M] 310 cases each (edge matrices, translations at the 32-bit extremes, random with a random pad), all 64 registers |
| `RotTrans(v0, v1, flag)` | real: `VXY0`/`VZ0` = `v0`, one `MVMVA(sf=1, RT, V0, TR, lm=0)` on the registers as they stand (RT and TR are the ones `SetRotMatrix`/`SetTransMatrix` loaded; they are not touched), `v1` = `MAC1..3` as words (no saturation: the fourth word is not written), `*flag` = the FLAG register word, **the same word is returned**. Leaves VXY0/VZ0, IR, MAC and FLAG as the command does | [M] 479 cases, all 64 registers (zero and identity matrices, translations to INT_MIN/INT_MAX, 16-bit extremes of the vector: 42 distinct FLAG words, incl. IR1..3 saturation and the error bit); the return and `*flag` equal the FLAG register in every case |
| `OuterProduct12(v0, v1, v2)` | real: `OuterProduct0`'s sequence with `gte_op(1)`: RT saved and restored, RT = diag of `v0`'s low halfwords, IR1..3 = `v1`, `v2` = MAC1..3 (the cross product `>> 12`, floor) as words, the fourth word not written; FLAG, IR, MAC are the command's | [M] 856 cases, all 64 registers (products around 2^12 and 2^15, 16-bit and 32-bit extremes) |
| `NormalColorCol(v0, v1, v2)` | real: VXY0/VZ0 = `v0`, RGBC = `v1`'s word, `gte_nccs()`, `v2` = the new RGB2 word | [M] 3,040 cases, all 64 registers |
| `VectorNormal(v0, v1)` / `VectorNormalS(v0, v1)` | real, [M]: IR1..3 = the low halfwords of `v0`'s components, SQR, S = MAC1+MAC2+MAC3 (32-bit signed), LZCS = S, `n` = LZCR, `IR0 = vnorm_table[((S << (n & ~1)) >> 24) - 64]` (192 entries computed on first use as `isqrt(2^30 / idx)`, integer arithmetic, equal to `floor(32768 / sqrt(idx))` for every index; the plan reaches every index 64..255, checked by `tests/test_redux_gtemat.py`; nothing of the library's results is stored), IR1..3 reloaded, GPF, result = MAC >> ((31 - n) >> 1); words (`VectorNormal`, returns S, fourth word untouched) or halfwords (`VectorNormalS`, void). Registers left changed: IR0..3, RGB0..2, MAC1..3, IRGB, ORGB, LZCS, LZCR, FLAG. **A zero sum (hang) or a sum of 2^31 and more (overflow trap) is never planned; the PC stops with `ps1_fatal`** [A] (tested natively in a child process: zero, wrapped-to-zero and `32767 x 3`) | [M] 4,712 / 4,708 cases, every table index 64..255, every `n`, components beyond 16 bits |


**libgte functions still without an HLE** (survey of the `jal` sites in `main.elf` and the 44 overlay ELFs, 2026-10-04; callers by overlay): `MulMatrix2` (shl_09, st06, st1a) was the only one left (none entered up to the stage rung's coverage run); it has an HLE since `m7-headers4`. `catan` and `ccos` (`psyq_catan`/`psyq_ccos`, game code in main only: `func_8001E83C`, `func_8001F23C`'s `func_80031198`, `func_80017618`'s heading and `ccos` sites) have an HLE since `m7-catan`. `SetRotMatrix`, `SetTransMatrix`, `RotTrans` (the play path's `func_80030628`, 9 of the 21 presses stopped on the first) and `OuterProduct12` (behind the still-asm `func_80033F04`) have an HLE since `m7-gtemat2`. `ApplyMatrixSV` (st00 6, st02 6, st16 4, st1a 5, 6 more overlays), `RotMatrixX` (st00 2 and 8 more overlays), `RotMatrixZ` (12 overlays, not st00) and `MulMatrix` (12 overlays and main) were the ones the stage path reaches or sits next to; they have an HLE now.

**The matrix calls and the GTE.** `make pc-gtemat` (below) compares, for every case, the return value, **all 64 GTE registers after the call** and the buffers the case looks at, with the original library in PCSX-Redux. Registers a call leaves changed are part of the contract ("[M] all 64 registers"): a later game command may rely on a loaded RT. The PC GTE and Redux's differ in the acknowledged classes of `config/pc_gte_acknowledged.yaml`; none of them showed in these 19 functions' 66,605 cases (`--count 3000 --seed 23`; the four play-path calls were measured with the default `--count 300 --seed 1`: 1,955 cases, all `MATCH`; `catan` and `ccos`, also with the default: 89,941 cases, all `MATCH`: the first one's plan is every 16-bit input).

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
| `SpuGetKeyStatus(mask)` | returns 0 | **[A] 0 = voice off**; [M] the plain smoke: 0 three times, 1 once; the scripted recording (below): 1 on 83 of 88 calls, 0 on 4, 3 on 1 | see the proposal below; a shadow of the last key-on would give the 1s (not the 3): not built |
| `SsUtGetVagAddr(vab, tone)` | returns 0 | **[A]**; [M] the original returned SPU memory addresses (36,192, 90,752, 36,192 and 336,512), [R] the game stores the value into a stack record whose only reader is `SpuSetKeyOnWithAttr` | no SPU memory is laid out; the SPU model (D9). Listed in `config/pc_libsnd_acknowledged.yaml` |

**The VAB layout and the transfer count** (public format [P], every number confirmed by the 7 opens; sizes and counts only). The head: a 32-byte header (form word `pBAV` at 0, file size at 0x0C, programs `ps` at 0x12, tones at 0x14, VAGs at 0x16), 128 program records of 16 bytes (to 0x820), 16 tone records of 32 bytes for each program (`0x200 * ps`), then 256 halfwords, the size of each VAG in units of 8 bytes; the head ends after that table: `hsize = 0xA20 + 0x200 * ps`. The body (the VAGs) is `file size - hsize`, and on all 7 banks it equals 8 times the sum of the table. The recorded banks (ps 3 to 7, 10 to 35 VAGs, bodies of 59,296 to 337,104 bytes) took 71 (id 0), 165 (id 3), 36 (id 2), 29 (id 3 again) and 97 (id 4) calls (banks 0 and 3 are opened twice, at boot and in the menu: 7 opens in all), each ceil(body / 0x800): 234 `-2` returns plus the final `id` in the 236 calls of the boot's or the menu's two loads. The stub sums the table when the bank is opened (so the number of calls follows from the header in `ps1ram`, not from a constant) and counts the bytes of each call down. The game copies the next 0x800 bytes into its staging buffer between the calls, so an immediate `id` would change what the RAM comparison sees; this does not.

**Decision 3, the head rewrite.** The original `SsVabOpenHeadSticky` rewrites the head in place: 534 to 584 bytes per bank, all between offsets 0x28 and 0x81B (in the 128 program records, up to bytes 8 to 15 of each 16-byte record). The probe's head-read measurement (a Read breakpoint on the head from the open to the `SsVabClose`, each load classified by the pc: library text or game): **the game's own loads of a head are 7 per sound start, 1 to 4 bytes wide, all inside one tone record** (the tone records start at 0x820 and are 32 bytes each; the loads are at bytes 2 to 0x17 of the record: 0x862-0x877, 0xCE2-0xCF7 and 0xC22-0xC37 for the records the menu and the first stage's load start) in the menu and the stage's load, and **none at all in the live frames**; the title has none. The rewritten range is below every one of them. The library's own loads (offsets 0 to 7 and the program records) are not run on the PC. **Recommendation: (a) is enough for the title, the menu and the first stage; (b) is not needed.** Two consequences for the RAM comparison (`make pc-ramhash`): the heads sit at `VAB_AREA + id * 0x1820` (0x8014B000 to 0x801528A0, five slots), and after an open the 534-584 bytes of each head differ between the PC and Redux; those pages need an exclusion (H.2 class `sound-staging` in `config/pc_ram_excluded.yaml`) unless (b) is built; I did not add one (not in the task, and the PC does not reach the opens yet). (b) becomes necessary only if a later game path reads program records (function `func_8001A744` reads tone records through a pointer, [R]; the SUPPORT overlay and other stages are not measured).

**`SpuGetKeyStatus`, a proposal.** The one nonzero return (1) came in the first stage's load, for a voice the menu keyed on and nothing keyed off (`SpuSetKeyOnWithAttr`'s voice mask 0x20000 two phases earlier). The game's path after the call is the same as with 0 (it only lets a lower-priority command lose when the voice is keyed on). A 24-bit shadow, set by `SpuSetKeyOnWithAttr`'s voice mask and `SpuSetKey(1, mask)`, cleared by `SpuSetKey(0, mask)` and `SsUtKeyOffV`, reproduces all four recorded values; it is not built (the user's option (a), and the title and menu do not need it). The contract check lists the one difference (and the four `SsUtGetVagAddr` ones) in `config/pc_libsnd_acknowledged.yaml` with their reasons; a count that changes is a failure.

**The sequence player (task m7-sndsep).** The plain smoke never reaches it. `redux_libsnd.py --press cd:9+400 START --press cd:9+700 CROSS --until-pass 7700`
(scripted input through the chained `redux/frame_probe.lua`; the run fails unless the frame log shows every press at its moment, released, and the endpoint at
that pass) writes `build/pc/libsnd/libsnd-sep.json`, which `make pc-libsnd` replays beside the plain recording (34 watched functions). [M] In the live first
stage: `SsSetTableSize(_, 4, 4)`; one `SsSepOpen(0x8013B000, 4, 2)` returned 0; one `SsSepPlay(0, 0, 1, 1)`; `SsIsEos(0, 0)` returned 1 299 times (once a
frame); `func_80070694(0, 0, 0x64, 0x64)` 299 times (`v0` ignored). The user path (START three times) gives the same calls with `SsIsEos` 4,516 times;
neither run closes or stops a sequence. The game keeps the access number in its slot (-1 = none) and stores `SsIsEos`'s result each frame in the slot's
"played" byte, which `func_8001AC58` reads to tell a repeated command from a new one. `SsSeqOpen`/`SsSeqPlay` have no stub: their only caller,
`func_8001AA8C`, is still asm.

| call | stub | source | what retires it |
|---|---|---|---|
| `SsSepOpen(addr, vab, n)` | the lowest free access number below `SsSetTableSize`'s s_max (at most 32); -1 when full, without a table, or for a bank outside 0..15; the SEP is not read | [M] 0 for the one call; [R] -1 = none; [A] the rest | the sequencer (D9) |
| `SsSepPlay(acc, seq, mode, l)` | void; mode 1 sets the sequence's playing bit, 0 clears it, others nothing; an unknown access number or seq >= 32 is ignored | [M] `(0, 0, 1, 1)`; [R]; [P] SSPLAY_PLAY/PAUSE; [A] | the sequencer |
| `SsSepClose`, `SsSeqClose` | void; frees the access number and clears its bits; unknown ignored | [R] `func_8001AC58`, `func_8001AA8C`; [A] one table for SEP and SEQ | the sequencer; a recorded close |
| `func_80070114(acc)`, `_SsSndPlay_8007013c(acc, seq)` | void; stop all / one sequence (clear the playing bits) | [R] the call sites; [A] the meaning (never called in a recording) | a probe that stops one |
| `SsIsEos(acc, seq)` | 1 while the sequence was started and not stopped or closed, else 0 | [M] 1 x299 (x4,516); [A] after a stop | the sequencer (a sequence never ends by itself here) |
| `func_80070634`, `func_80070694` | void, volumes recorded, no effect | [M] `func_80070694` x299; [A] `func_80070634` the same shape | the SPU model |
| `SsSetMono` | void | [R] `func_8001AEF0`; the option is not set in any recording | the SPU model |

`make pc-libsnd` over both recordings: 26,912 game calls replayed, 3,048 returns compared, 2,871 equal, 177 acknowledged (`SpuGetKeyStatus` 85, `SsUtGetVagAddr`
92). The `SpuGetKeyStatus` difference is behavioural: the game compares the result with 1 only to let a lower-priority command lose, so a repeated sound
command the original drops, the stub plays.

**Tests.**
- `pc_sndtest` (`src/pc/sndtest/`, `make pc-test`, `make pc-san-test`; links `libpcrt.a`, no game data, no SDL3): every stub's return and recorded arguments on hand-derived cases; `SsVabTransBodyPartly`'s count on synthetic heads built from the layout above: a body of exactly 0x800 (1 call), 0x808 (2), 0x7F8 (1), 0x1000 (2), three VAGs adding up to 0x808 (2), the smallest (8 bytes: 1), no VAG at all (1), and two bodies that mimic the game's own sizes (71 and 165 calls); two ids interleaved (the counts and the `-2`s are per bank, the bank that finishes first is not disturbed by the other); other sizes (0x1000 twice, size 0 and negative refused); the reject cases (id out of range, wrong form word, 0 and 129 programs, 256 VAGs, a file one byte below its head, a failed open leaving an open bank alone); the head untouched by open, transfer and close (Decision 3 (a)); the reserved-voice rule; the names table; a head outside `ps1ram` aborts with a message. `pc_sndtest --replay IN OUT` is the C side of the contract check.
- `make pc-libsnd` (`tools/pc/libsnd_check.py`; needs the probe's `build/pc/libsnd/libsnd.json`, so `make redux` and one run of `tools/pc/redux_libsnd.py`; not part of `make`, `make check` or `make pc-test`): writes the game-code calls of the recording as `replay.in` with, before each open, a synthetic head built from the probe's numbers (programs, VAGs, the table's sum, the file size) at the recorded address in a scratch `ps1ram`, runs `pc_sndtest --replay`, and compares every return in the width of the stub's C type; the stubs that return nothing are listed as "return ignored". One run: 2,978 game calls, 1,290 returns compared, 1,285 equal, 5 acknowledged; the exit is 0 (equal or acknowledged), 1 (`call #N name: ours X Redux Y`) or 2 (setup). An acknowledgement (`config/pc_libsnd_acknowledged.yaml`) names the count, the one value the stub may return and the reference values it may differ from (`SpuGetKeyStatus`: stub 0, Redux 1; `SsUtGetVagAddr`: stub 0, Redux nonzero): a changed stub return with the same count is a DIFF. The probe (`redux_libsnd.py`) fails a log in which any call has no recorded return and refuses an existing output that has another hard link. Output only under `build/pc/libsnd/` (the `pc-cd` path rules). Tests: `tests/test_libsnd_check.py` (includes the whole check on a synthetic recording through the real stubs when `pc_sndtest` is built) and `tests/test_redux_libsnd.py` (the probe's parser, validation, analysis and runner with Redux mocked, static checks of the Lua file).

**`make pc-game` after this task.** The game's `main` now runs `__main`, the sound set-up (`func_80019DE0`: `SsInit`, `SsSetTableSize(4, 4)`, `SsSetTickMode(1)`, `SsSetSerialAttr(0, 0, 1)`, `SsSetSerialVol(0, 127, 127)`, `SpuSetEnv`, `SsStart`: each recorded once with the arguments Redux saw) and enters its frame loop, where it spins on `Frame_vsync_count[0] < lim` (`src/main/game.c`, `func_80011C90`): `pc-game: FAIL (no exit within 20 s: hang)`. That is the vblank (the clock's vblank callback is not driven by a game thread yet): the idle hook, M7 task 12. No `pc_missing_*` stop remains before it.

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

### Typed twins

[S] A handler address in disc or overlay data is called through `PS1_FN(T, v)`, and `tools/tablecheck.py` checks that the C definition of the handler has exactly the type `T`
(a call through another function type is undefined on the host, an empty body or not). One function can be reached by dispatchers of different types:
`func_8001DEDC` (`src/main/game_80017618.c`, empty, no C caller) is the filler entry of 95 handler tables in 23 overlays, called as `void(StgRec *)` (51 tables, 17 overlays),
`void(TitleCtl *)` (38 tables, 5 overlays: st03, st05, st06, st07, st13) and `void(s32 *)` (6 tables, st0f). Every overlay has one dispatcher type for it. The PS1 passes whatever
a0 holds, so one definition serves all; the PC has **one definition per type**:

- `func_8001DEDC(TitleCtl *)` stays the main function (the R4 table maps the address to it), and `src/pc/runtime/fntwins.c` defines the twins `func_8001DEDC_stg(StgRec *)` and
  `func_8001DEDC_s32(s32 *)` and the table `pc_fn_twins` (`PS1_FN_TWIN(fn, twin)` in `fntwins.h`: a function, its twin; the kind of a twin is its own type, and a twin of a type with no kind in `PS1_FN_KIND_LIST` is a compile error).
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

**`PC_HOOK(sound_request, cmd)`** (`func_80016798` step 2, `src/main/game_800155A4.c`): the sound request with the command alone. The original calls `func_8001A008` with the command in a0 and nothing else (a1/a2 are what `Cd_wait_idle`'s frames left), and a prototyped C call cannot be written. `PC_HOOK(...)` is empty on the PS1 and cannot stand in for the call, so the site is an `#ifdef VERSION_PC` / `#else` pair whose PC arm is only the hook; the PS1 arm is the call through an unprototyped function type, which keeps the original's instruction stream (`make check` and `diff.py` prove it). Chosen over a general `PC_HOOK_ELSE(name, ps1_stmt, ...)` form: there is one such site, and a statement-level macro that selects the PS1 statement would be a second, unrestricted way to write different game behavior per build (the objection to the earlier `PS1_OR_PC`, which is gone). `pc_hook_sound_request(cmd)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) makes the typed call `func_8001A008(cmd, 0, 0)`. `hooks.c` lives in `libpcrt.a`, which the programs without the game link too, so its reference to `func_8001A008` is weak (the hook is only called from game code, which defines it). Why 0 and 0, for this command: the consumer of command 0x41 (kind 1 in `D_8008241C`, `func_8001AC58`) reads the queued word +4 only for being nonzero (nonzero skips the shortcut for a slot already playing the command) and never the word +8, so the zeros take the ordinary path and nothing else is selected. Other callers do pass nonzero payloads for their own commands (`game_800485E4.c`: `(0x81, 1, 0)` at line 4646, `(0x84, 0, 0x64)` at line 4220); this is not a convention of the sound request. `src/pc/functest/func_80016798.c` checks the queued record (byte 0 = 0, +2 = 0x41, words +4/+8 = 0) through the production `func_8001A008`.

**`PC_HOOK(marker_make, ...)`** (st19 `func_80106CF4`, two sites, `src/ovl/st19/text.c`; acknowledged deviation, m7-headers10 r2): the PS1 code calls `func_8010E99C` (six parameters, `text_8010B7F4.c`) with five arguments; the sixth, `flag` (bit 0x20 of the made object's byte +6 is set or cleared by it), is the callee's read of the caller's outgoing-argument word at sp+0x14, which `func_80106CF4` (frame 0x38, fifth argument at sp+0x10) never writes: old stack content, no constant value. Each site is an `#ifdef VERSION_PC` / `#else` pair like `sound_request`: the PS1 arm is the call through the five-parameter `MakeMarkerFn5` cast (the original's instruction stream), the PC arm is the hook alone. `pc_hook_marker_make(pos, a, b, n, w)` (`include/pc_hooks.h`, `src/pc/runtime/hooks.c`) makes the typed six-argument call through the R4 lookup (`PS1_FN`, address `ST19_MARKER_MAKE_FN` in `include/memmap.h`) with **flag 0**. The 0 is the project's native residue policy (`PS1_RESIDUE`), **not** a proven PS1 value: reproducing the PS1's stale byte would need runtime evidence or a modelled PS1 stack. Effect of the choice: the made marker object's bit 0x20 of byte +6 is cleared.

**`PC_HOOK(hit_queue, ...)`** (st03 `func_80111F98`, r2): `func_80051B68` takes four arguments, the PS1 caller passes three (`val` is a stale `a3`). PC arm: `pc_hook_hit_queue` passes val **0** (`PS1_RESIDUE` policy, not a PS1 value). Test `st03_func_80111F98.c`.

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
- **The callback** that raises the counter is `func_800123FC` (installed by `VSyncCallback` in `Game_system_init`, and again by the scheduler's restart path in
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
- `hle-state`: the Psy-Q library's own variables, which the PC never writes (no library code runs) or the HLE keeps differently (`D_80098A98` and the generated set below).
- `documented-deviation`: a difference of an HLE that this document documents (the eight ordering-table first words `ClearOTag(R)` writes: "libgpu HLE").
- `timing`: a loop-pass word that hides a real, known one-pass difference of the PC's CD timing (`D_80098828`, `D_80098934`, `D_80098960`, `D_800C0CC4`, `D_800C0D54`; "Attribution", Timing). These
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
a site outside the section's contents, a reused LO16 of a symbol with no HI16 in the section) reaches the **whole candidate data interval** (`main_DATA_START`..`main_BSS_END`, below the symbol too: the target may be negative), for a direct reference and for a data-table entry alike, and a reference through a data section symbol (`.data`/`.sdata`/`.bss`: the link places it, the objects do not say where) reaches
everything, so no candidate is masked; neither occurs in the current build (0 of 21,942 relocations undetermined; of the 6,222 HI16/LO16 pairs all 6,222 are table pairs, 0 reused LO16 sites). The reached storage is every definition of every reached name, by address span (an unsized symbol is one byte, an alias or an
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
breakpoints saw two CPU writes (PC `0x8001C314`, in `func_8001BB4C`'s range) to the two kept bytes of the word `0x8016734C` (the MDT chunk's last two bytes, the kept half of that entry): the masked half is still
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

**The same lag in the Jev cross-check** (m7-jevdiv r1; every figure from `replay build/pc/jev/dry-default-xc12k/script.txt` on both backends). The first behaviour difference the Jev player found (pass 5205, the first `stun`: the knock-back yaw
3704 on Redux, 3960 on the PC) is not a bug in the hit code. `func_8004174C` (`src/main/game_8003BE40.c`) turns the player by `rand() & 0x100` - 0x80, so the hit is -128 or +128 by one draw. The `rand()` results are the same sequence on both
backends (the 2,196 draws up to the hit are equal, value by value), but the two consume it differently: from the stage's first actor update on, Redux draws 14 numbers a pass (the per-frame wrappers `func_8010226C`, `func_801062EC`,
`func_80104864` each draw once per actor) one pass earlier than the PC, so at the hit Redux is at draw 2,181 (5178, bit 0x100 clear: -128) and the PC at 2,167 (8522, bit set: +128). The cause is the lag above, once more: the 14th
`Cd_request_finish` (the stage's data) comes at pass 4482 on Redux and 4483 on the PC (`cd` 14 and the Game_work state byte 3 appear one state line earlier on Redux; every line of passes 4460-4492 is equal otherwise), and the actors'
updates start one pass later. Nothing shows in the player's state until a draw matters. **Proof:** a scratch patch (not kept) that skips 14 draws at the PC's first actor update makes the strict `replay --compare` of the script against Redux `SAME to pass 5230` over that window (71 state lines, step 1; unpatched, the same window agrees only to pass 5204). In the long patched run (whole script, step 6) x/y/z/yaw/hp/gmode/stun/lock/fire then agree from pass 4500 to ~6480, through the fight and the death at pass ~6000 and the game-over screen, but
that is field agreement, not a strict `SAME`: `cd` still differs at three sampled passes (4776, 4848, 4950: a finish a pass later on the PC), `txt` differs at 58 sampled passes between 4500 and 6480 (first at 4560, PC 1388595 vs Redux 1388596: the text-position lag of the cross-check section in `docs/emulator.md`), and the finish transition itself
differs before 4500. The evidence points to no correction in the hit code or the random generator; the discrepancy that remains open is the timing model (the finish lag above), whose cause is still undetermined. The remedies the timing paragraph lists (a per-pass CPU constant, a replay
of Redux's pass timing, comparing at state-based moments) are possible experiments, not known fixes: this experiment moves the random state, not either timing model, so it cannot say which one would remove the 14-draw offset. A second, independent difference follows in the same replay: after the death the game-over scene (`func_80016798`, main state 9) steps on from its step 4 when the pad word
has bit 8 or `func_8001A0A8(0)` (`SsIsEos` of the jingle) answers 0; Redux steps on at pass 6481 (the script has no START there, so the jingle's end), the PC's sequence "never reaches its end by itself" (`SsIsEos` stays 1, "libsnd/libspu stubs", retired by the sequencer D9), so the PC
waits at step 4 for START. Both are one-pass or sound-model limits, not game-code bugs.

Next (user's call, with the timing paragraph's options as possible experiments): until the finish lag is understood and modelled, the measured agreement of the default-preamble script is the unpatched window 5160-5230 to pass 5204 and, with the scratch draw skip, the strict `SAME` over 5160-5230 plus field agreement in x/y/z/yaw/hp/gmode/stun/lock/fire to pass ~6480 with the `txt` and `cd` differences above; whether a per-pass CPU constant or a Redux pass replay would give a longer strict agreement is untested. The sequencer (D9) would end the game-over jingle. A press script that gives START in the GAME OVER screen avoids the second difference.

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
   *Counts* (per pass, both sides): 1 `DrawSync(1)`, 2 `DrawSync(0)`, 1 `DrawOTag`, 1 `PutDispEnv` (while `D_80098A8C` is 0) and `VSync(1)` 1-21 times; Redux additionally `VSync(-1)` 45-90 times a pass (the original library's own polling, which the
   HLE does not call), and a few heavy passes (pass 4,253: 16 vblanks, followed by a 0-vblank pass), where every PC pass is exactly 2 vblanks (the virtual clock, "Clock and pad"). Between `cd:11` and `cd:12` Redux takes 22 vblanks in 5 passes,
   the PC 12 vblanks in 6 passes.
   *Cause.* `src/pc/cd/cd_drive.c` follows psx-spx: the first response of ReadN/ReadS after a Setloc carries the Seek bit (0x40) until the first sector, and Read (0x20) only afterwards. Redux never shows Seek (the deviation Q3/Q5 of
   "Measured record", kept on the user's hybrid ruling of 2026-10-02: psx-spx wins where Redux contradicts it). The loader (`func_8001B89C`, state 3) polls the status for 0x20, so on the PC it finds it one pass later than on Redux. Tried and
   reverted: giving the first response Redux's status; the offset is then +1 at `cd:2..12` throughout (odd), so all buffer phases would flip, the title-logo included (it agrees today by the +2 of the offset at CD 9). The pass counts
   per CD event are thus a model property, not a bug of one pass: the PC's pass is not the Redux pass, and the state words that differ at these moments are the buffer index, its address and the display start (buf, db, sy) only.
   *Acknowledged* (`config/pc_frame_acknowledged.yaml`, class `timing`): `load-first-slip` (0 px), `door-pre` (70), `door-a`, `door-b` and `door-end` (52); the entry's optional `state: [buf, db, sy]` lists the state words the
   moment may differ in (never the stage, the window word, the display mode or the pass counter; the pixel count is judged as before, and a listed word that now agrees is a note). **`door-a` and `door-b`** are judged by an
   explicit alternate-image reference, `alt:`: the PC's `door-a` is compared with the Redux picture of `door-b` (pinned 6,195 px) and the PC's `door-b` with Redux's `door-a` (pinned 11,086 px); the same-moment state words are still compared
   (and the same-moment pixel count is printed, 76,800, not pinned), so a solid, unrelated or merely same-moment frame is a DIFF (tests: `tests/test_pc_frame.py`, `test_a_solid_or_unrelated_frame_fails_an_alt_moment`). `alt` belongs to class `timing` with `state`;
   its target must be another moment of the list, whose Redux picture is loaded even when `--only` leaves that moment out. `menu-new-game` (`cd:9+500`, 320 px, row 201)
   is class `gpu`, R9, by the geometry of item 5 (not replayed). The other new moments match.
   *Kept on purpose.* The Seek bit stays as psx-spx has it (the user's hybrid rule of 2026-10-02; orchestrator ruling on the bufphase question, 2026-10-07): no runtime change, the phase slip is acknowledged, not fixed.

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

A FUNCTIONAL function (`#ifdef NON_MATCHING` C, `docs/PLAN.md` REQ-5) is compiled by the PC build and by the PS1 non-matching build (`configure.py` passes `-DNON_MATCHING`: `make nonmatching`/`make nonmatching-check`); the default matching build selects the asm branch, so `make check` does not validate the FUNCTIONAL C, and nothing there ever runs it. `pc_functest`
(`src/pc/functest/`, in `make pc-test`; `tests/test_configure_pc.py` covers its build edge) is the native test that does: it links the game's C the way
`pc_game` does (`libpcrt.a`, `libgame.a`, `libpcovl.a`, `libpcstubs.a` in one `--start-group`, `syms.ld`, `arena.ld`, `--gc-sections`; no SDL3, no `pc_main`),
so a test calls the real compiled function, `NON_MATCHING` body and `PS1_P`/`PS1_A` translation included, on synthetic PS1-layout data it writes into `ps1ram`
(no game data). Prints `pc-functest: PASS (N checks, M function(s))` / `FAIL (...)`, exit 0 / 1; `--list` names the tests, `--only FUNCTION` runs one.

**Parallel run (`make pc-test`):** `make pc-test` runs `tools/pc/functest_par.py` (`docs/commands.md`) instead of the serial full run: one `pc_functest --only F` process
per function, at most `$(PC_JOBS)` (12) at once under `nice -n 19`, the longest first (seconds of the last run in `build/pc/functest-times.json`), each with a 4 GiB
address-space cap and a 1,800 s timeout, in its own process group; the summary line has the serial run's format with the checks and functions summed (the 30.5 million
checks are the same either way). A child counts as a pass only with exit 0, no `pc-functest: FAIL` line and exactly one `PASS (N checks, 1 function(s))` line with N > 0; `--list` is supervised like a child; what a
child leaves in its process group is killed when the child exits; the times file must lie inside `build/`. The serial run took ~20 min; 211 processes at 12 at once ~6.5 min (the longest function, `func_80051F08`, ~5.5 min, bounds it). Every test
in its own process starts with fresh RAM and fresh statics, which is at least as strict as the shared process, **except** that it cannot see one test leaving state that
disturbs the next. The serial full run, `build/pc/pc_functest` by hand, remains the way to catch that cross-test interference; run it when a test is added or changed
in how it restores `ps1ram`, and now and then.

**Quick tier (`make pc-test-quick`, m7-pctest-quick):** for iterating, `functest_par.py --quick` runs the functions that depend on a file changed since the merge-base with
`master` (`tools/pc/functest_select.py`: the compiler's own dependency lists from `build.ninja` and `ninja -t deps`: the test's unit and the production function's unit,
headers included; shared code such as the runtime, the harness or a header they include, and a git failure, run everything and say so on the QUICK line) and every function whose last full run took 30 s or less or has no time recorded; the 34 slowest unchanged ones are skipped and printed.
Measured 2026-10-16 at 12 jobs: the full `make pc-test` 7:17 (functest 396 s, 35,622,900 checks, 227 functions); `make pc-test-quick` 83-86 s (functest 42-45 s,
193 of 227 functions, 20,900,763 checks; the runtime programs ~21 s; `make pc` with nothing to build ~21 s). A uniform scenes knob was not added: the 254 test files fix
their random counts in their own loops, and cutting them would weaken controls the full run keeps. The quick line is `pc-functest QUICK: PASS (N checks, M of T functions; K skipped,
full run: make pc-test)`; a quick PASS is never a substitute for the full run before a commit that touches PC code or tests, or before a merge.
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

**Tested so far** (145 entries, 23,651,681 checks in all: 140 FUNCTIONAL functions, the three MATCHING ones `func_80040E00`, `func_80040E9C` and `st00:func_80111CD0`, and the two card entries `card_layer` and `card_pack`, which test groups of functions, with `make pc-test`'s `pc-functest: PASS (...)` line the authority): `func_8002D22C` (above); and, from the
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
(title rung; the title records' fill: the guard bytes, the zeroed words, eleven 0x38-byte records, the flag-byte branch, KSEG1 sources whose stored pointer comes back as KSEG0; 4,044 checks, 4,092 since task ptrfix r1, which added 24 cases with the table entry on the record's own +0x20/+0x22 words),
`func_8002D0D0` (title rung; the two shift-block loops: word positions and strides, header counts, the offset sum, the block lying inside array A; 1,722), `func_8002D004` (title rung, calls `func_8002D0D0`; the offset
(x / 6) * 0x3300 | (x % 6) * 0x2A by the multiply-high against a 64-bit division, every x below 700, edge and random 32-bit values; 12,538), `func_80017B24` (boot rung; the fade overlay's tile and
mode packet: the enable halfword, the colour bytes, the buffer index 0..255, the OT link; 2,935), `func_80012BC4` (boot rung; the four thread slots, the TCBs' status words, the nine routine words,
the running-slot word, KSEG0 and KSEG1 table words; 804) and `func_8005D298` (title rung; the sprite quad: every POLY_FT4 field, the size override, the 8-bit texture sums, the OT link, two calls in a row,
the advanced primitive pointer, a KSEG1 pointer coming back as KSEG0; 4,885). Findings: (1) `func_8002D0D0` (**fixed by task aliasorder**): the C read the block's pointer B once, before the first loop, the asm re-reads it after the loop; the two differ only when
the block lies inside array A (the asm stores through the new word). The C now reads it after loop A, and translates each array only when its count is not 0 (the asm dereferences nothing otherwise); the alias case runs in every default run (its `PC_FUNCTEST_PROBE_ALIAS=1` probe is removed), and moving the read back before loop A (test unchanged) fails 1 of 1,722 checks. The only caller, `func_8002D004`, passes the two fixed blocks, and
whether array A can ever contain one is not settled: the shipped HEAD00/HEAD01 chunks that hold them load with their arrays clear of both blocks (functest5 review), but a write through a pointer elsewhere is not excluded. (2) `func_80022FD4` and `func_8005D298` keep a KSEG1 pointer as it is in the asm; the PC build's `PS1_A` answers KSEG0, which the tests expect.
(3) Two mutations of the C are equivalent mutants (no input shows them): the sign extension of the halfword fields of `func_8005D298` (only the low 16 bits are stored) and of `func_80022FD4`'s `h1C << 16`.
Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_80012BC4` 1 (`Game_system_init`), `func_8005D298` 21 `jal`, `func_80022FD4` 25 (all in overlays), `func_8002D004` 2, `func_8002D0D0`
2 (both in `func_8002D004`), `func_80017B24` 1 (`func_80011C90`); the arguments they pass were not audited, so no input bound is claimed.
The stage rung's second test, `func_80044C94` (m7-stage15; the effect record's set-up by its kind byte: every value 0..255 of the byte, the three source bytes at
their symbols' offsets, guard bytes around the record, an asm model in the asm's branch order and a table by construction; 8,192 checks; task ptrfix r1 added cases with the record lying on `D_80097DE4` and r2 removed them again: that layout was misaligned, so no valid input distinguishes the two read orders and the C's order is pinned by `PS1_ORDER()` alone, the header says so).
The stage rung's third, `func_800323FC` (m7-stage17; the actor record's second animation tick: hold count at +0x101, entry at +0xFC; every control byte, holds
1, 2, 0, 0x80, 0xFF, 7 and random, three fills, and non-transition cases whose entry address lies outside RAM: the asm follows the entry only when the hold
count reaches 0, so the C must not translate it earlier (m7-stage17 r1 review); 19,696 checks).
The stage rung's fourth and fifth (m7-stage18): `func_800329D4` (the pose frame decoder: every animation number 0..255 for the first frame, the four
flag combinations at +0x170/+0x171, three scratchpad fills, same-slot cases; a 64-bit window on the bit stream and the asm's word masks as two models;
13,312 checks) and `func_800325D4` (the pose chain with its real callees: the record, scratchpad 0xC0..0x200 and the stack area compared; modes, shift
bytes and scales at their edges plus 200 random cases; the sine table `D_80092348` filled from a formula through its symbol; the four libgte matrix calls
run on the HLE in both models, so the HLE itself is `make pc-gtemat`'s to check, not this test's; 3,605 checks).

The stage rung's sixth to eighth (m7-stage19): `func_800514FC` (the actor record's trigger lookup over a synthetic scene built by `trigscene.h`; an
asm-style walk over the raw `ps1ram` bytes as the second model; 14 C mutations caught, one equivalent (`tile < 0` for `tile <= 0`: tile 0 is never listed);
not reached: table indices 2..7, type bytes other than 0..7 and 0x14..0x17, sub-part count 0, cells beyond RAM; 27,006 checks), `func_80050C2C` (the
trigger's scene, request and pool effects: 131 literal fixture rows by construction, each also run through the asm model on the same input (model ==
row == C, the whole image: request, sound record, flags, actor record, CD queue, scene record and all 45,444 bytes of the actor pools), 20,000 random
triggers; the file carries `DATA-OK` for its 2,784 synthetic hex literals; 80,919 checks) and `func_80051A78` (the pickup: 27 literal rows, each also
through the asm model, 4,000 random cases; 16,271 checks). A model-only mutation fails each fixture runner (m7-stage19 r3).

The stage rung's ninth to thirteenth (m7-stage20; each with literal fixture rows also run through the asm model on the same input, random sweeps, C
mutations and a model-only control): `func_8004B6AC` (the collision move; 21,572 checks, 21,285 when written), `func_8004B414` (the position update after it, on the
game's box-test table `D_8008AA24` and the production box callees, no scripted callee; 13,661 checks, 13,600 when written), `func_8002C794` (queue one record for the drawing
pass, every load where the asm loads it, three literal overlap rows; 13,578 checks), `func_80027F78` (vertex projection, fog colour, OT hook; 4,560 checks)
and `func_80019C20` (the per-frame music hook; 6,026 checks). **Not covered when these were written:** everything behind `func_8004BDC8` (9,532 bytes, asm): `func_8004B414`'s x/z
results and mixed axes, `func_8004B6AC`'s BDC8 call, result and x/y/z corrections, and the asm box tests of table indices 4..7; `func_8004B6AC`'s test kept
a labelled stand-in box test for its correction shifts (not a production callee, no evidence about BDC8; `docs/hard.md`). User decision 2026-10-05: the gap
was accepted until the stage path reached `func_8004BDC8`, which then became a big stop. It is closed (m7-bdc8 and m7-bdc8c, below): `func_8004BDC8` and the box tests of
indices 4..7 are C with their own tests, and both tests run the production chain; no scene of either test reaches indices 4..7 (`func_8004B414`'s scenes use the
first-part types 0x00..0x3F and >= 0x100, `func_8004B6AC`'s table has traps there), so those tests have no evidence about the dispatch to them.

Round 6 (functest6) added six more, again with two independent expectations (by construction and an instruction-by-instruction asm model in the test) and 2-5 hand mutations of the C that fail the test (in the task's report): `func_8004E490` and `func_8004E750` (stage rung; the left- and right-leaning slanted-wall box clips behind `func_8004E304`'s table `D_8008AA24`, entries 2 and 3 of the type's high nibble: the sign flip at 0x25 / 0x35, the four scratchpad offsets, the interpolated edges by truncating division, the three-way return, inverted and degenerate boxes, raw halfword edges, 40,000 random cases, a case whose 32-bit product wraps judged by the asm model alone; 364,694 and 364,049 checks), `func_8002D320` (stage rung; the blend of two keyframes: destination and source record of 0x14 bytes from the two halves of the argument, counts of the two lists in two bytes, two words of each 12-byte entry plus the offset, indices up to 0xFFFF, list layouts that overlap or coincide, list addresses that are no RAM address behind a zero count; 13,408), `func_8005DCDC` (title rung; the map bitmap's visited bits: the gate bit 0, the cell by floor division by 512 of two signed halfword differences, nine signed offset pairs, the unsigned bounds against the row's width and height, the byte at (w * y + x) >> 3 and the bit of the COLUMN (x & 7), which differ from the byte's own bit index unless the width is a multiple of 8; the largest map's last cell (254, 254) reached with origin -32768 and position 32767 (base cell 127, offset 127: byte 8128 loses 0x02) and the same inputs with width or height 254 rejected; 75,691), `func_80039A60` (title rung; the ring's head record and its command: the count word decremented before the record is read, commands 0..6 and unsigned larger ones, the 57-word copy both ways, the mode byte at +5 of the source block, compared in every case; 21,277) and `func_8001E6C0` (title rung; the camera move's start: eighteen word stores and two byte stores at their symbols' offsets, 16-bit shifts of the whole register, 12-bit masks, the callee `func_800398E0(0)` doing nothing; 12,517).
Findings: (1) `func_80039A60`, command 4 with a nonzero count (**fixed by task camalias**): the asm copies D_8009A478 to D_800A3958 and THEN sets the mode byte D_800A395D (inside the destination block, at +5) to 4; the C declared the byte as its own object, so the host compiler stored it BEFORE the copy and the copy's byte won (the PC object had the store ahead of the block stores in commands 3 and 4; command 3 came out right only through the schedule). The C now writes the byte through the block (`*((u8 *)D_800A3958 + 5)`, PS1-layout) after the copy; the test compares the byte in every case of the default run, its `PC_FUNCTEST_PROBE_ALIAS=1` probe is removed, and moving the byte's store ahead of the copy in the C (test unchanged) fails 313 of 21,277 checks. The only caller is `func_80038894` (a script over `asm/us/**`); which commands the queued records carry at run time was not audited. (2) `func_8002D320` (**fixed by task aliasorder**): the asm loads the four list addresses before loop A, the C loaded list B's after it; they differ only when loop A's output lies on the destination's or source's B-address word. The C now loads all four before loop A (the PC object: the four loads at 0x40-0x73, the first loop-A store at 0xA7; before, list B's at 0xB0 and 0xC3) and translates a list only when its count is not 0; the test has both layouts (the destination's and the source's word) in every default run, its probe variable is removed, and moving the destination's, the source's or both loads after loop A (test unchanged) fails 1, 1 and 2 of 13,408 checks. Nothing in the shipped data was checked for such a layout. (3) The wall clips are reached only through `D_8008AA24[(type & 0xF0) >> 4]` called with the type (< 0x100) in `func_80048EA4` (C; the eight functions that also read the table (`func_8004920C`, `func_80049470`, `func_80049C54`, `func_8004AF28` (C and tested since m7-stage21), `func_8004B6AC`, `func_800514FC`, `func_80052674`, `func_80052B04`) were not audited); the test also feeds arg1 values the game cannot (negative, 0x125); the C caller guards `type < 0x100`. (4) `func_80039A60`'s head `D_80097D6C` is stored only with 0 (`func_80039A38`), so the test's other head values are beyond the game's. Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_8002D320` 132 `jal` sites, all in stage overlays, `func_8001E6C0` 89 (86 in overlays, 3 in main), `func_8005DCDC` 1 (`func_8005DCB4`), `func_80039A60` 1 (`func_80038894`), `func_8004E490` and `func_8004E750` no `jal`, one data word each (the table above); the arguments they pass were not audited, so no input bound is claimed beyond what the findings say.

Round 7 (functest7) added six more, again with two independent expectations (by construction and an instruction-by-instruction asm model in the test) and 5-9 hand mutations of the C per function that fail the test (in the task's report): `func_8004B1E0` (stage rung; the 0x101-window cell test of a position against the column/row grid, the unsigned compares, the 16-bit grid sizes up to 0xFFFF, the tile read as a signed halfword, the duplicate scan and the stored low 16 bits; 158,503 checks), `func_8005C8A4` (title rung; the menu's repeat step: the player gate, the limit byte against 7, the two H cases, the byte counter's wrap and the step looked up through `func_80037604`; 220,057), `func_80052528` (title rung; the four actor pools, 2/16/4/32 records at their strides, each with its own in-use word tested by a variable shift, the callee `func_80052644` run for real on records that match and records off by one bit; 94,418), `func_80067E6C` (boot rung; the fifteen records filled from five tables, or restored by the 0xF0-byte copy for any nonzero argument; 189,962), `func_800664BC` (boot rung; every field of the Game_work reset and the mode byte from the flag byte's sign and the unsigned stage halfword; 276,188) and `func_80042238` (title rung; every branch of the record check with the real `func_8004324C` and the sound stub's two key-offs; 128,044). No C-versus-asm difference was found. Limits: the sound stub records only the call count and the latest argument, so a change of the first key-off's voice in `func_80042238` alone is not seen (the count, the order and the last voice are). Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_8004B1E0` 7, `func_8005C8A4` 0 `jal` and 1 data word (`D_8008D7C0`, a table of routine addresses), `func_80052528` 28 (18 of them in overlays), `func_80067E6C` 1 and `func_800664BC` 1 (both in `func_80015634`, which passes `func_80067E6C` the low bit it just tested: only 0 and 1 reach it), `func_80042238` 160; the other arguments were not audited, so no further input bound is claimed.

Round 8 (functest8) added six more, again with two independent expectations (by construction and an instruction-by-instruction asm model in the test) and per-edge hand mutations of the C that fail the test (in the task's report): `func_8001DA8C` (boot rung; the Sce flag set with its list and sum side effects: the flag-bit area, the three list modes, the dependent clear through `func_8001DCD0`'s model, the special values around 0x528 and 0x53A..0x5C3; 93,636 checks), `func_8001F5E4` (title rung; three sound ids kept in step with three Player_work bytes: the signed byte indices, the byte halved by the arithmetic shift, the signed compare of the third against 2, the equal/different states of the three remembered ids and the kind-6 records `Cd_enqueue_6` appends in order; 80,887), `func_8002E7A8` (boot rung; the actor-pool reset: the eight pools' zeroed ranges to the word, the record kind/index bytes at +1, the 16 zeroed counter words, the player pool only for a nonzero argument judged on the full word, the two last zeroings; 142 checks of two 0x2D400-byte windows each), `func_80033A28` (title rung; the animation-frame unpacker: 75 12-bit fields packed LSB-first by an encoder in the test, the sign-extended first vector, the skipped pad halfwords, the in-place read/write overlap between the unpack and its own input, every one of the 65,536 index pairs of the two tables, tail bits set and clear; 137,682), `func_8002FA38` (title rung; the entry lookup: the class of the type byte through the C `func_8002FE74`, the 0x60 to 0x10 remap on byte 2 at 0x80, null and non-null keys, signed counts, matching entries just beyond the count, every class's effect, the not-found stop at the trap address caught by the fatal hook; 59,181) and `func_80014394` (not in the fncov rungs, which stop short of it; the PC run reaches it on the title demo's path; the two textured quads and their OT link: every packet byte, the library's page and clut values, the pad halfwords left alone, the link and length bytes at the edge values, packets and buffer at several places; 1,522; **a real difference, kept out of the default run**: with the primitive pointer word at scratchpad 0x70 in the uncached view (KSEG1) the asm advances the address as it is and stores it back as a KSEG1 address, the C stores the KSEG0 address of the same place (`PS1_P`/`PS1_A`); the packets and the table entry come out the same, only the pointer word's top bits differ; `PC_FUNCTEST_PROBE_KSEG1=1` shows it, the test header and the FUNCTIONAL comment record it; a script over the asm tree found 134 stores through a literal 0x1F800070 pointer (25 store a word loaded from memory, 91 a register plus a constant, 13 a call result, 5 not traced by a backward walk of at most 40 instructions) and the table that seeds the pointer at the frame flip (six words at `D_800806EC`) holds KSEG0 values only, but the values reaching the other stores were not followed and the row index was not audited, so whether any writer stores a KSEG1 address is unknown). Callers by a script over `asm/us/**` (`jal` and data words naming the function): `func_8001DA8C` 29 in main and 544 in overlays (the constant arguments seen at 458 of the 573 sites span 0x1..0x7E8; the rest not audited), `func_8001F5E4` 6 and 2, `func_8002E7A8` 2 (both pass the constant 1, so the zero argument is never used by a caller; the test covers it), `func_80033A28` 4 and 31, `func_8002FA38` 3 (three one-instruction wrappers that fix the table address), `func_80014394` 1; the arguments the others pass were not audited, so no input bound is claimed.

Task ptrfix (r1 and r2, 2026-10-05) added eight tests and extended two (`func_80022FD4` and `func_80044C94` above) for the functions in which the C loaded or stored in a different order from the asm (the audit of `.team/ptrorder-r1-report.md`); each test builds its expected state **by construction from the asm's order**, with guard bytes around every record, in a layout in which the two orders differ, and says in its header which instruction order it follows. The C fixes that came with them keep the asm's order with `PS1_ORDER()` (`include/ps1ptr.h`: a compiler barrier under `VERSION_PC`, nothing on the PS1, `make check` unchanged), because the host compiler moves a load from a `ps1_to_host` pointer across a store to a global it does not see aliased. `func_8003BE6C` (mode 0, the actor record's reset: the callee clears first..last **inclusive**, so the sixteen words 0x474..0x4B0 and not 0x4B4, one word too far on the player's record; the player's record at its real address and a second one, D_800C1B92 bit 0x80 clear and set, every byte of the record starting at a sentinel; 20 checks, 12 fail on the old C), `func_80036D40` (the "arrived" path of a chase record: the stored object word is a KUSEG address (no 0x80000000) and the counter and the word at +4 are both loaded before the counter's store; an ordinary flagged word and one whose +4 is the counter itself, counters 2 and 4; **the three asm callees are labelled stand-ins in the test file, not the production callees** (`func_80036294`, `func_80033F04`, `func_80049C54`; the closure's stubs are weak since this task, `PC_MISSING_STUB`, so a test program may define one), `VectorNormalS` is the real HLE; 28 checks; the old C aborted on any real arrival), `func_80034EB8` (the near-object pick: the record count is read after the real `func_80035508` has run, a layout in which that function zeroes the count itself; `func_80035724` is a stand-in that snapshots its vector argument; 7 checks), `func_8002C8CC` (the queued record's height: `+0x56`, the count and `+0x16` are read where the asm reads them, with an actor inside the queue, an actor whose `+0x16` is the count word and a full queue; 4 checks), `func_8001E968` (class 0x20 only, through the real `func_80031418`: the halfword at d+4 is read before the two zero stores, with d outside the slot, at act+0x50 and at act+0x54; 3 checks), `func_8001EC0C` (the camera script's opcodes 0x03, 0x06, 0x16 and 0xFF, and a script lying on the pointer word itself, so `sc[3]` is read before the pointer's step; 2 checks), `func_8004A060` (the epilogue only: `box[5]` and the 0x12C offset are read before the marker's store to scratchpad 0xFE, the box on the scratchpad at 0xF4 and in `ps1ram`; 14 checks) and `func_80048EA4` (the entry's 8-byte copy to scratchpad 0xC0: both words are loaded before either is stored, `pos` at 0xBC..0xC0 and in `ps1ram`, a grid width of 0 so the rest of the call is empty; the C now loads the two words with `memcpy`, because the plain unaligned loads were undefined; 6 checks). Limits: `func_80035508` itself is unchanged (its C clears the second table entry through a cached pointer to the old object, where the asm reloads the entry and clears low RAM 0xC0; the reload needs a host mapping of address 0 and is not done); the `func_80044C94` fix is a guarantee, not shown by a failing input; the audit's other rows (the primitive-link pattern, the eager `PS1_P` translations, the aliasing targets no game table reaches) were not changed (ptrfix r1 report).

The stage rung's fourteenth to twentieth (m7-stage21, r1 and r2; each with literal fixture rows, an asm model on the same input, seeded random sweeps, hand mutations of the C and a model-only control; the **complete literal image** of every row, the start snapshot plus only the changes the asm makes, unchanged bytes included, and a **collateral-store control** (one stray store applied to the model's and the C's result must still be rejected by the literal image) come from `src/pc/functest/fullimg.h`; the mesh tests and `func_8002786C` also compare all 64 GTE registers against a closed-form second reading of psx-spx in `meshtest.h`; the three mesh functions' declarations are shared with production in `include/meshdraw.h`): `func_80027BE0` (the triangle queue of a player part's mesh; 3,123 checks), `func_80027D94` (the quad queue; 3,135), `func_8002786C` (the player parts drawer, chained over the parts with the matrix product and translation from the initial memory; 2,593), `func_8004AF28` (the collision probe of a point: the whole scratchpad window 0x30..0x13F, the point's two words read before either scratchpad store and given at an aligned, an odd and an overlapping address, the signed record height crossing at 32,747/32,748 and boundary-biased random heights; 16,237), `func_8003C88C` (the actor record's frame step, 53 record rows: 27 with recorders in place of the handlers (the "supplemental dispatch coverage") and 26 **with the game's own handler table**, the C handlers run for real and each asm handler bound to a labelled stand-in that logs its entry before and after; 18 of the 26 are the PRODUCTION rows of actions 7 and 8 that run `func_800400B8` through its real helpers (m7-stage22, below); the two direct asm callees `func_800426F8` and `func_80042734` are the closure's stubs in a child process, which print their name and return without effect, only the cumulative set first reached by the rows being compared (`func_8004174C` has been C since m7-userpath2); 5 parent checks, the rows' own checks run in the child) and `func_800319F4`, `func_80031A4C` (the pool slot free, 88 bytes each: the slot by the multiply-high, the whole pool and the four mask words as the literal image; 3 checks each). **Not covered:** the effects of the 30 asm handlers of `func_8003C88C`'s two tables (the rows with the game's table run the production C handlers, the asm ones are the labelled stand-ins) and of its two stubbed asm callees (`func_800426F8`, `func_80042734`: only which table entry was taken and which stubs were reached is checked, as a first-reach set, with no call-count, argument or order equivalence and no callee effect); some of the random cases of `func_8003C88C` rely on model-equals-C for the scratchpad; the second read of `D_80098550` in `func_80027BE0`/`func_80027D94` (a tag value used as the new bias puts the index outside the ordering table, so no input shows it; the order is pinned by `PS1_ORDER()` and a codegen check). `func_8004AF28`'s test has 42 hand mutations, 35 caught in r1 and one more (the record-height mutant) in r2, the survivors being equivalent mutants listed with their bounds in `docs/hard.md`; `func_80051BAC` and `func_800400B8` of the same task are MATCHING and have no test.

**m7-stage22 and m7-stage23** (the scripted path from `func_80040818` to `func_8003DA34`; stage22 r1 to r3): `func_80040818` (the ledge step, 724 B: the ceiling, wall and
two floor probes; 12,413 checks), `func_80040B68` (the request step, 664 B; 40,233), `func_80037440` (the slot count against the limit table, 244 B; 40,168) and
`func_800497CC` (the wall probe, 1,112 B; 16,737) are FUNCTIONAL; `func_80040E00` (40,156) and `func_80040E9C` (20,105) are MATCHING and have native tests as well
(`chain.h`'s runner and literal tables). Each has complete literal images (the initial snapshot plus independently derived changes), a collateral-store control
(`fi_control`), every fixture row also through an independent asm model (model == literal == C), seeded sweeps with path-coverage asserts, the real callee chains,
model-only controls, and hand mutants of the C (61 / 66 / 33 / 30 / 23 / 33 in the order above, all caught but the equivalent ones listed in `docs/hard.md`).
`func_80040818`'s expected scratchpad window 0x30..0x13F is part of every row's literal image since r3: built from the initial window and the row's own data, with no
production callee and no model run (the last probe's point, the vector words, and a hand-derived per-row table for the cell list, the trimmed box and the marker);
shared-callee scratchpad stores outside the point and vector ranges are caught (mutants of `func_80048EA4`, `func_8004B1E0` and `func_8004E304`; the r2 test passed
all three). `func_80037440`'s counter wrap is unreachable for the counters 0..15 (zeroed first) and reachable for negative ids, which two literal rows and 1/8 of the
random cases cover; its limit-table window holds every cell the selectors -128..3 with the modes -8..17 can read. `func_8003C88C`'s test now runs `func_800400B8`
through its real helpers (18 PRODUCTION rows of actions 7 and 8, which also pin the counter window of `func_80037440`: stale counters seeded, an empty pool, explicit
mode and selector, and two live-slot rows; 5,000 random cases). **Not covered:** `func_80040818`'s success path through `func_800400B8` (it needs a wall scene: the rows
use its two early answers 0 and the random cases never reach it, counted 0; its own test pins it, so a `func_800400B8` that skipped the call is not caught by
`func_8003C88C`'s test); in `func_80040E9C` the selectors 0, 2, 4 and 6 store values with bit 2 set (0x86 / 0x45) and so never restart the animation, the restart through
`func_80041DDC` is reached only by the selectors 5, 7 and every selector outside 0..7, negative ones included (the selector is a signed halfword, so they take the default tail; there the restart also needs bit 2 of +0x174 clear and the two animation bytes equal); 1 and 3 return at once after their +0x174 store. Per-function stops during the batch were not
measured, only the final one (`func_8003DA34`, pass 7340). m7-stage23: `func_8003DA34` (the scripted-action step of a player record by its phase byte +0xA, 552 B:
seven phases, the mask halfword +0x11C loaded once at entry, the phase re-read after each callee; the real callee chain `func_8003E068`, `func_80042044`,
`func_80042154`, `func_80041E90`, `func_8002FEA4` (with the libgte HLE and the sine table), `func_80041DDC`, `func_800423A0`, `func_800423C8` and the sound queue of
`func_8001A008`; 49 literal rows with complete images, each also through an independent asm model, a collateral-store control, 20,000 seeded cases with path-coverage
asserts, 10 flawed models, 80 mutants of the C of which 72 are caught and 8 equivalent (the dead +0xAD store behind a forcing `func_80041DDC`, the `u8 0xFF` / `s8 -1`
compare, the mask re-read no callee observes, `s16` / `u16` truncation, an `s16` mask, an `s8` switch on the phase, the disjoint order of `func_8003E068` and
`func_80041DDC`); 20,166 checks).

**ptrorder-t** (r1, r2; the renderers whose primitive link the C wrote with the bit-field `setlen` / `addPrim`, which keeps the slot's top byte, where the asm stores
whole words: `addPrimLen` / `addPrimsLen` in `libgpu.h`): `func_80029608` (9,145 checks), `func_80029C18` (8,526), `func_8002A6E8` (9,164), `func_8002CBDC` (9,197) and
`func_8002D50C` (9,150) have the stage21 rule's tests (`rendtest.h`, on `meshtest.h`'s GTE closed forms and `linktest.h`'s scene set-up): a complete literal image of
everything the function changes (regions plus all 64 GTE registers), built from the row's own numbers and a closed-form GTE, never from the C or the model; an
independently traced asm model and the real C, both run from the same snapshot and compared to it; all 2 MiB of `ps1ram` and the whole scratchpad outside the listed
regions unchanged; controls: a collateral stray byte (3 variants), the old `setlen` / `addPrim` form (must differ on dirty rows with a link, equal on clean or no-link
rows) and one deleted store, load or command per field in the model (13 to 19 per function, each caught by a row); the dirty-slot rows; 3,000 bounded seeded random scenes
comparing model and C (memory and the 64 registers). One non-link store of the C deleted by hand in each file fails its test. `func_80025900` (the face splitter, 9 checks)
has a link-path test only (`linktest.h`: the ordering table, the named tag words, the write pointer and the fill; its header says it is not the full-image fixture). Limits:
`func_8002CBDC`'s literal rows use only a zero radius or quarter-turn angles (the sweeps fill the sine table by a formula, restored afterwards); in `func_8002D50C` a line
record's third vertex is stack residue in the asm and zero in the C, so the registers a line record leaves (V2, SXY2, SZ3, IR, MAC, FLAG) are not claimed against the asm
and the literal rows keep the camera's z at 0x90, and the pad halves of a quad's stack words differ (the GTE ignores them); the rows of the other three stay inside the
closed-form GTE domain (depth 1..0xFFFF, H < 2 * depth); a scene whose slot leaves the ordering table is not covered. `func_8002466C` (the 3 x 3 split callee of
`func_80025900`) is FUNCTIONAL C, has no test of its own, and links with the bit-field `addPrims`, which matches its asm (`and 0xFF000000` / `and 0xFFFFFF` / `or`).

**m7-bdc8 and m7-bdc8c** (the listed big stop `func_8004BDC8` and its callees; batches A, B, C). Batch A: `func_8004EF90` (448 B; 315,907 checks), `func_8004EA10` (704 B;
366,876), `func_8004ECD0` (704 B; 365,104) and `func_8004F150` (764 B; 323,876), the box tests behind `D_8008AA24`'s indices 4..7, and `func_8004F8BC` (812 B; 60,068),
`func_8004FBE8` (812 B; 60,064), `func_8004FF14` (724 B; 60,067) and `func_800501E8` (536 B; 60,073), the wall moves on BDC8's path: FUNCTIONAL, one pc_functest each
(`boxtest.h` / `wmtest.h`: complete literal images of every row, model == literal row == C on the result and the whole image, a collateral-store control, seeded sweeps of
40,000 cases per box test and 60,000 per wall move with path-coverage asserts, mutation controls). Batch B: `func_80050400` (1,032 B; 90,100) and `func_8004F44C`
(1,136 B; 110,113), the contact moves (`wm400.h`'s model shared by both tests; `func_8004F44C` runs the production `func_80050400` and batch A's callees, no stand-in; each
asserts every move path at least 200 times). `func_80050808`, `func_800508BC`, `func_80050970`, `func_80050A24`, `func_80050A90` and `func_80050AFC` are MATCHING, with no
test of their own (every test above runs them). Mutation controls: the wall moves `func_8004F8BC` and `func_8004FBE8` 36 caught and 2 equivalent survivors (`D2 >= 0`
for `> 0`: `e[1]` is never read when S+0xD2 is 0); `func_8004FF14` and `func_800501E8` 47 caught and 5 equivalent (the same two, and `az <= ax`, `dx >= 0`, `dz >= 0`,
equal on the boundary); `func_80050400` 51 caught, none surviving; `func_8004F44C` 67 valid, 65 caught, 2 equivalent (`D0 >= 0` and `D4 >= 0` for `> 0`). Model-only
controls: a wall test runs one row through a deliberately wrong model and asserts each model path at least 200 times; a box test runs every row through ten wrong models
(the return, the wrote flag, each output word, each box halfword) that the row runner must reject, and asserts aggregate return and pass counts, not a count per path.
**A finding of r4:** `func_8004F150`'s y-low clamp replaces the value by y0 when y0 < value (asm 8004F3FC, `slt a1, v0`); the first model, construction and literal rows
had repeated the C's other reading (all four written from the C and the symmetry with the x clamp), so the test could not see it. The model, the construction and the 12
literal rows that change (the row with box 0..10 square and P (5, 5): F4 was 0, now -2; and eleven more) were re-derived from the asm's operand order (a separate
evaluation of the asm's register sequence, not committed); with the C put back to `f < y0` the test fails 30,022 of 323,876 checks, and the model with the reversed
comparison is rejected on the two rows that tell the senses apart. The comparison sense and the stores of `func_8004EA10`, `func_8004ECD0` and `func_8004EF90` were
checked against the asm for the same slip: none. **Limits:** the batch A wall-move tests never alias arg0 and arg1; batch B's two functions also run 30,000 cases each
with arg1 == arg0 (the asm stores arg0's halfword, then loads arg1's: an aliased call adds twice; model == C); `func_8004FF14`'s trapping inputs (den 0, INT_MIN / -1) are
skipped in the sweeps (5 of 60,000 cases) and avoided by the rows, not tested. Batch C: `func_8004BDC8` (9,532 B, the collision of the working position with one box part
by its type; 400,075 checks): the memory it touches is one image (the box words in `ps1ram` and the scratchpad window 0xB0..0x13F); every callee runs for real; three
readings of every row (literal, an independent asm model in goto form, `bdmodel.h`, and the C); 179 literal rows over the 86 jump-table entries; a model-only control and
the collateral-store control; 400,000 seeded random cases, 647 skipped because the model predicts a division trap, leaving 399,353 model-versus-C comparisons, with every reachable branch asserted; 48 hand
mutations of the C, caught bar three equivalent ones. `func_8004B6AC` and `func_8004B414` now run the production `func_8004BDC8` (m7-bdc8c: `func_8004B6AC` 48 rows, 15 of
them the former scripted-stand-in rows replaced, and 7,000 sweep cases; `func_8004B414` 24 rows, 5 new, and 4,500 sweep cases): BDC8's arguments, its nonzero results, the
adjustment's additions of S+0x106 / 0x108 / 0x10A, the shifts of nonzero corrections and the result bits 0x300 / 0xC00 / 0x3000 alone and combined. The shift of S+0x10E
to S+0x114 is not shown by deleting it: the walk clears S+0x10E at entry and no reachable callee writes it, an unreachable, equivalent survivor. Two literal rows of
`func_8004B6AC` give a result of two axes (0x501: x then z; 0x1101: y then x, each over three passes with one `func_8004F44C` probe per pass); the other combinations (ties
between probes, mixed signs, the remaining BDC8 bodies) are checked against the model in the sweeps only, since with the production callee a position change is whatever
BDC8 does and no scripted position exists to write them from.

**Division traps (san-div, r1 and r2).** `make pc-san-test` stopped on `func_8004B414`'s test: a random case with a flat part reached a division by zero in
`Bdc8_slope`. The asm guards every division in `func_8004BDC8` (`bnez; break 7`, and the `break 6` test for INT_MIN / -1), so the C, which divides plainly, is faithful and
the input is one the PS1 traps on; the plain build only passed because the SIGFPE handler dropped the case (3 of 4,500). The three tests that run the production
`func_8004BDC8` (`func_8004BDC8`, `func_8004B6AC`, `func_8004B414`; a breakpoint count over ten other tests, `func_8003C88C`'s and `func_80040818`'s among them, showed no call) now keep such inputs out. `func_8004B414`'s
generator gives every part a nonzero height and box extents of at least 10, so no divisor is 0, and a SIGFPE in its model chain or its C is a failed check, no longer a
drop. `func_8004BDC8` and `func_8004B6AC` skip a case only when the asm model predicted the trap (`DIVI`, and `bd_ff14_trap` for `func_8004FF14`'s denominator); an
unexpected SIGFPE in the model's callee chain, or in the production call, is a failed check (`n_unexp == 0` in `func_8004B6AC`; `BD_OK(0)` in `func_8004BDC8`). Each test
has a control that injects a SIGFPE into one phase and requires exactly one detection with the counters otherwise unchanged (`trap_control` in `func_8004B414` and
`func_8004B6AC`, `bd_trap_control` in `func_8004BDC8`, whose literal row 20 takes the injection); making the injected production-phase trap a skip again fails the control.
The same run found `func_80040E9C`'s test indexing `sel_hit[8]` out of bounds in a model-only control (a test bug, fixed with `if (sel < 8)`); no production code changed.

**User path (m7-userpath, 2, 3).** `func_800341BC` (336 B, FUNCTIONAL; appends a record to the near-object table `D_800A2F48` and copies 8 source bytes to up to 24 objects
selected by `*(f + 4) & D_80098798`; 42 checks): the memory it touches is six windows (9,424 bytes: the count, the mask, the table, `D_800A32E0`, the object pointers and an
area with the source, the record and the objects, not the whole of RAM); three readings of every row; 34 literal rows, 14 of them overlap rows (source, +4 word or object
stores on the count, the mask, the new entry, `D_800A32E0[n]` and the source); the collateral-store control and a model-only control; 30,000 seeded scenes (17,932 clean,
also against a construction from the description, and 12,068 overlap scenes of 12 kinds) with coverage asserts; 39 substantive hand mutants of the C, 34 caught and 5
equivalent survivors, one of which (`f & 0xFFFFFF` for `f & 0x7FFFFF`) is equivalent only for a main-RAM `f` (a scratchpad `f` would show it; no fixture has one).
`func_8004174C` (760 B, FUNCTIONAL; 8 checks): 72 literal rows (complete images) + a goto model of the asm over the production callees (`func_8005D8C4`, `func_8005D938`,
`func_8005D98C`, `func_80041A44`, `func_80031198`, `ratan2`, `psyq_rand`) + 40,000 seeded cases with 46 path counters, each at least 150. The record is placed three ways: A
(apart), B (the callees' globals `D_800BBD81..94` inside it, `D85` = `rec[0x71]`, which pins the loads of `rec[0x73]` and the health halfword after the calls) and C
(`D81` = `rec[0x71]`, one row, which pins the last `rec[0x71]` load after the state-helper calls; the sweep does not reach place C). Four flawed-model controls (the
multiplier unsigned; the final `rec[0x71]` read after the angle block but before the helpers, which only the place-C row fails; `rec[0x73]` hoisted; the `ratan2`
arguments swapped), each failed by rows; 130 hand mutants of the C, 125 caught and 5 equivalent (the sign of two halfwords under `& 0xFFF`, the order of two pure callee
tests, `flags` for `flags & 0x41000000` into `func_80041A44`, `<= 0` for `< 0` where 0 is stored back as 0). `catan` is a stand-in of the test (the library function has no
HLE: `psyq_catan` aborts if reached; not covered: the real `catan`, the BIOS `rand` sequence beyond the formula seeds, the compile-order differences). `func_8003F5D8`,
`func_80040AEC`, `func_80031198`, `func_80041A44` and the four `D_800BBD8x` helpers are matching C and need no test. `func_800411DC` (788 B; 111,037 checks),
`func_800414F0` (604 B; 309,739), `func_8003B140` (312 B; 20,196), `func_800317AC` (120 B; 66,426) and `func_8005CCF4` (520 B; 101,464): literal rows with complete expected
images and a collateral-store control (a flipped untouched byte in every compared window of copies of both results; for `func_800414F0` both windows), an asm model equal to
the literal rows and the C, flawed-model controls, seeded sweeps with path-coverage asserts, and mutation runs of the C (r1: 41 run, 40 caught and 1 equivalent for
`func_800411DC`; `func_800414F0` three equivalent survivors; `func_8003B140` 43 of 43; `func_800317AC` 30, 28 caught, one equivalent and one for a negative argument no caller
passes; `func_8005CCF4` 67, 60 caught, 7 survivors argued equivalent or uncovered). `func_8005CCF4` runs the production `func_8005D298` and compares its primitives; its
model executes the asm's steps in order on one image (the flag store and every draw applied at once, later loads reading the updated image), with 27 literal rows, 11 of
them overlap rows derived by an independent byte-memory simulation (not the C), nine flawed models (four that only the overlap rows reject), and half of the 20,000 seeded
scenes overlapping; since r3 every row and scene asserts that the object and the table's `s16` array are halfword aligned and the primitives word aligned (the PS1 faults
otherwise), and the byte-field aliases (offsets 0xD, 0xE) now take the parity of their field. `func_800414F0` and `func_800411DC` seed all 64 GTE registers (`gtefix.h`),
restore the same state before the model and the C, and compare the complete register state against an independently built expectation (RT, IR, MAC, FLAG and LZCS / LZCR as
the callees `ApplyMatrixLV` and `SquareRoot0` leave them, every other register as seeded), with register-corruption controls (each of the 64 registers flipped in copies of both
results) and GTE-only flawed models. `func_800317AC` has two more flawed models for stray stores, and its model takes the `srlv` amount mod 32 as the asm does (UBSan found the
shift by 32 in a flawed model). `func_8003234C` and `func_800414F0` have one prototype in every file (`include/seekrec.h`). Not covered: stages 5 and 6 of `func_8003B140`
(`func_8003BC44` calls asm functions there) and a stored address outside RAM; a negative argument of `func_800317AC`; a player index outside 0..3 for `func_8005CCF4`; a record
or an owner box that is not word aligned for `func_800411DC` and `func_800414F0` (the asm's `lw` would fault).

**Big stops (m7-bigstops, r1, r2).** `func_800318D8` and `func_80031930` (the pool-free callees of `func_8002EE90`, with `poolfree.h`'s shared pool model; 3,814 checks each;
10 and 8 mutations, one equivalent survivor each: the `& 31` removal), `func_8002EE90` (1,304 B, already C: frees the pool records of a 10-bit flag word through the pool
tables `D_800B51B0`, `D_8009F108`, `D_800C3580`, `D_800BFB20`, `D_800A2D08`, `D_800BF118`; six windows, 45 literal rows, seeded sweeps of 4,000 and 2,500 seeds with
path-coverage asserts, six flawed models, 41 mutations of the C all caught; 53 checks) and `func_8005E144` (2,228 B, the map overlay's drawing, a leaf apart from `rsin`, `rcos`
and `SetDrawArea`; 86 checks). The test of `func_8002EE90` also covers a PC-side fix next to it: `func_80052528` takes the record's PS1 address as `s32` (it was a `u8 *` that
the PC truncated). `func_8005E144`: twelve windows; 26 literal rows, 17 ordinary (all 20 tile cases and the default, the early return, every cell test) and nine **overlap
rows** (a rect on a primitive, or a primitive on `D_80098034` / `D_80098934` / `D_800B51C4`) whose expected words are the original asm run on a small R3000 interpreter (not
committed; it reproduces two ordinary rows exactly before it is trusted); the model transcribes the asm's loads and stores in order, so a value the asm loads after a store to
overlapped words is the stored one; a 6,000-case sweep of the model against the C with path counters; eighteen flawed models each failing a literal row (the first version's
readings fail the overlap rows only); a collateral-store control over all twelve windows; the sine table filled by the test; the KSEG1 form of the primitive pointer comes
back as KSEG0; one asm load (`D_80098794` at 8005E1E4) has no overlap fixture, since any overlap leaves RAM in the asm and the C alike; `PS1_ORDER` is defensive on this
compiler, no row depends on it (removing it passes). The r1 test (11 windows, 17 rows) passed with a C that read the visited cell's tile, the cursor scale and the display
buffer in a different order from the asm; r2 re-audited every load (the C loads the ten globals after the G4's five stores, the tag word and `D_80098934` before the `y3`
store, and reloads `D_80098034`, `a`, `c` and `b` where the asm does) and the r1 C fails rows 17, 18, 19, 20 and 24 of the r2 test. 79 mutations of the r1 C, 76 caught and 3
equivalent survivors (the `0x800` / `0x7FF` rounding that no table value reaches, and the two tag words' low bits that the link overwrites); the r2 C's mutations: the tile
at the visited cell, the first quad's scale kept, `D_80098934` / byte 0 after `y3`, and `b` cached are each caught. Not constructible as a fixture: the reload of `D_80098794`.
The stops measured in r1: the user path (`--press cd:9+400 START --press cd:9+700 START --press pass:4400 START --frames 12000`) stopped at `func_8004174C`
(`frame_calls=4420`), the scripted path (`--press cd:9+400 START --press cd:9+700 CROSS --frames 9000`) at `func_80040818` (7340); neither moved because of this batch.
The next stops of the user path (m7-userpath4): `func_8003AC24` (main, the HED lookup of the node paired with a key: literal rows, an asm model, flawed-model
controls and seeded sweeps; 72,223 checks; the final C is 108 bytes against the original's 120, 15 differing lines); `st00:func_8011216C` (the per-frame step of a
stage-object record: the state handler by byte +8, the IDX node for kind 0xA, bit 1 of byte 0 for kinds 0xA and 0x17, the colour 0x808080 / 0x2404040 from three RTPS
projections and a depth interpolation; 856 bytes of C against 836, 59 differing lines: hand-written GTE code and the division): 20 literal rows (the image, the SZ /
MAC / SXY registers by hand), the asm model on the real `RotMatrixY` / `ApplyMatrix` / GTE, nine flawed models, the collateral-store control, 60,000 seeded cases,
path counters above 150 for each branch; 120,622 checks; 35 mutants of the C, 33 caught, 2 equivalent (matrix words overwritten or multiplied by zero); the division
of 0x80000000 by -1 (the asm's `break`) is **not exercised** and not shown unreachable (with a rotation camera matrix the values stay far below it);
`st00:func_80111718` (the reset of a stage-object record at the start of a stage: the stage's opening scenario flag cleared through the 30-slot jump table over the
stage number, stage 0: 0x630, 9 and 14: 0x610, 19: 0x620, 20: 0x609, 26: 0x605, 29: 0x604, 25 and 28 none; then the state handler; FUNCTIONAL because the jump table
sits in the overlay's head data, which a C `switch` cannot reuse): 14 literal rows, the asm model, ten flawed models (two delay a store until after the callee), the
collateral-store control, a recording double of `st00__func_80111810` that snapshots the whole image at its entry (compared with the model's and a literal entry
image) and changes the record (the closure's stub is weak), 40,000 seeded cases; 40,034 checks. The r1 C cleared the flags at stages 25 and 28 and its test repeated
the slip (the r2 test, built from the decoded table, fails it in 4,484 checks). Since m7-userpath5 the double is gone and the test runs the real callee over six
hand-derived entry lists (empty, one in the box, two in the box with keys -1 and 5, key 0, one outside the box, key -1 in the box), with the pad words, their
copies, the pair array and the player halfwords in the image; controls 1..10 rejected (9 delays the `D_801224ED` store, 10 now the `+0x1C` store: the old
event-clear control is an equivalent mutant on this path, where the callee neither reads nor sets an event flag); 40,040 checks.

m7-userpath5: `st00:func_80111810` (1,216 bytes of asm, the per-frame walk of a stage record's trigger list; FUNCTIONAL-first by the user's ruling of 2026-10-07,
a 20-minute look left 98 to 117 differing lines of register assignment): 15 literal rows with complete images and handler-call lists (every branch: empty list,
branch A edges of the classes 0x20/0x40/0x60/0xE0, branch B range tests on both axes, negative cells, key -1, first code 0xFF, notify against handler, handler
pokes, KSEG1 aliases), a goto/register model in the asm's load/store order, handler doubles in a private R4 table that poke the image on their n-th call, the
collateral-store control, 18 flawed models, 50,000 seeded cases (each compares the whole image and handler log) with path counters above 150; 46 checks (the
assertions over the rows, controls and sweep, not the cases); 44 mutants of the C, 35 caught by a check, 9 by a crash or address abort, none survived. Not covered:
target pointers outside the three modelled areas. `func_80036D40`'s test now runs the real `func_80036294` (matched) and counts its two calls; 28 checks. Both paths
now stop at `pc_missing_lib: SsSepOpen` (from `func_8001AC58`, matched).

m7-sndsep (after the sequence-player stubs, "libsnd/libspu stubs"): three `st00` functions FUNCTIONAL, each after a short match attempt and a permuter run
(`docs/hard-ptrorder.md`). `func_80115B64` (116 bytes, one line short: the assembler's operand order of `addu at,v0,at`): hand rows incl. the queue written over the
record's index and over its node word (the model loads both after the queue write, as the asm does), 6,000 seeded cases with counters for both overlaps, 13
flawed models (two cache the index or the node word early) and the collateral-store control; 28 checks. `func_80115D38` (188 bytes): every edge, wrap,
sentinel and miss row a literal image built from the initial snapshot, run through the real C and the model alike, 6,000 seeded cases, 11 flawed models each
rejected through the fixture runner; 27 checks. `func_801159F8` (84 bytes): 21 hand rows, 6,000 seeded cases, 9 flawed models; 13 checks. Mutants of the C: 9,
11 and 10, all rejected. Both paths then stopped at `st00:func_80114774` (196 bytes of asm).
m7-userpath6/7/8: twelve box-entry state handlers of `st00` matched (`func_80114774` ... `func_80115330`), `func_801137A4` matched, and `func_80112568`
(372 bytes, a stage-object state handler: the tile gate and the effect record queued in `D_800BE6D8`) FUNCTIONAL (`docs/hard-ptrorder.md`): 14 hand-derived rows against
complete literal images (incl. the record whose +9 is on the count word, the counts 0x7FFF and 0x50649), a model in the asm's order (incl. the tile lookup of
`func_80048C60`), a collateral-store control, 25 flawed-model controls, a seeded sweep of 8,000 cases with 24 path counters (queue slot, list store and effect
record over the record's bytes, the count word and the table, the record's +9 on the count word, counts up to the last list word of ps1ram); 48 checks. 26 of 27
mutants of the C rejected (the survivor re-reads the count after the list store, which the host compiler moves back before it; rejected once a barrier forces
it). The effect record's bytes +0x12/+0x13 are normalized to 0 (stack residue in the original; the consumer `func_8002D50C` reads the word into VZ0, low halfword
only). Both paths now stop at `st00:func_80111CD0` (1,180 bytes of asm).
m7-card-t7 (lane 3; `docs/pc-card.md` "T7"): the card layer of `game_80064060.c` in C (Group A: 11 functions, nine matched) and the save-data packer
(Group B), tested on the real card HLE. `func_80064A7C` (the memory-card ready check, FUNCTIONAL; 1,353,004 checks): the C against the asm's block sequence
written as a client of the BIOS calls, both on the card HLE from the same world, compared on returns, event records, clock, model state (change flags,
generations, attached slots, every open descriptor's fields, the directory search), both images and all of `ps1ram`; hand rows, a deterministic case for the
software flush before `_card_load` (a duplicate-delivery fault: return 0, ready events 0x10), a 6,000-case seeded sweep (card states, stale events, injected
faults and duplicate deliveries reaching the ERROR, hardware-nonzero and load-other branches), 14 flawed-model controls (13 rejected; the hardware flush before
`_card_clear` is unobservable, backed by a 1,536-case fault grid), 17 mutants of the C (16 killed, the survivor that flush); the restart after `_card_clear` ≠ 1
is not reachable on the HLE (asserted). `func_80064C08` (the free blocks of a card, FUNCTIONAL; 558,028 checks): rows run through the C and a model that loads
the pattern symbols and subtracts and shifts as the asm does (0..15 files, absent card, swapped pattern symbols, a device-less pattern, differing tails, size
words that wrap or have the high bit set; no row with a non-zero terminator, which leaves the pattern unterminated), and 3,000 seeded directories (one in eight
with an odd size word) against the model and the construction; three flawed models rejected (pattern literal, signed shift, tail literal); 10 of 13 mutants
killed (survivors: the pattern's terminator byte on either slot, zero in the real data, and an equivalent `firstfile` test). `card_layer` (not a function: the
end-to-end check of Group A and `Card_init`; 8,408 checks): ready, present?, free blocks, save/load of 0x1F00 bytes under DASH00-04 on both cards, list ×5,
format, the NEW branch, a full card, size edges with the left-open descriptors' fields checked absolutely, the save header frame, and 374 controls of the
observation itself (`cf_obs_selftest`); C == model in every scenario. `card_pack` (6,934 checks): the save-data packer `Save_image_build` and its callees
`func_80067D10`, `func_8003B420`, `func_8003BD0C`, `func_8003BDC0` (all MATCHING, tested because the card layer's save path runs through them) against models of
the asm's load/store order and a by-construction image, on 480 seeded worlds over the whole `ps1ram`, hand rows for stages 5 and 6, 11 flawed-model controls,
37 selected mutants killed; and the packer's 0x1F00 bytes saved through the C card layer into the HLE image and loaded back in four scenarios, C against model,
with absolute sizes, block counts and checksums.
m7-userpath9: `st00:func_80111CD0` (1,180 bytes, the stage spawn-list walk; listed FUNCTIONAL-first by the user, 2026-10-07, but the short attempt matched it,
so it is MATCHING; tested because its C runs on the PC with `PS1_ORDER()` barriers, `PS1_P` follows and unaligned copies): 13 complete fixture images, the
collateral-store control, 20 flawed models, 16 path-coverage assertions and a seeded sweep of 2,389 accepted cases out of 2,500 (111 with an outside-RAM flag read
dropped, none endless); 40 checks. Mutants: 54 attempted, 53 executed, 49 rejected, four passing: the zero- against sign-extended halfword before `<< 16` is
equivalent for all 65,536 values, and the three barriers removed one at a time give the same PC instructions on this compiler (equivalent for this build only);
one did not build. `func_80031518` (main, FUNCTIONAL, the allocator of the 32 records of 0x10C bytes at `D_8009CF88` with the in-use word `D_800987CC`; 124 bytes
of C against 128 of asm): complete literal images, the collateral-store control, a model in the asm's order, flawed-model controls, a seeded sweep with path
counters; 7,011 checks, 13 of 13 mutants rejected. `func_801062EC`, `func_8010648C`, `func_80104864` matched (no test). Both paths now stop at
`st00:func_80104A08` (476 bytes of asm, four lines from a match: `docs/hard-ptrorder.md`).
m7-userpath10: `st00:func_80104A08` FUNCTIONAL after one more 20-minute permuter run (`docs/hard-ptrorder.md`): its five callees (`func_8002F9C4`, `func_80036478`,
`func_80048E6C`, `func_800322A8`, `func_8001DA58`) run for real on a synthetic record, descriptor, animation and frame chain with a sine table; 16 literal rows with
the complete image of every window the fixture writes plus every other byte of `ps1ram` (2 MiB) and the scratchpad compared with the starting state (15
outside-window stray-store controls, the restoration checked), the twelve translation bytes +0x174..+0x17F masked (the caller leaves the matrix translation
uninitialised); 17 flawed models; 30,000 seeded cases with path counters; 61 mutants of the C, 55 rejected, 6 equivalent (two of them the `PS1_ORDER()` host barriers:
the orders differ only for a record holding the global's own address, invalid on the PS1 too); 30,066 checks. Both paths now stop at `main:func_800346AC` (2,060
bytes of asm, from `func_8003450C`; listed FUNCTIONAL-first by the user, 2026-10-07).
m7-card-t8 (lane 3, r1-r4): the card screens in C. `func_80013CA0` (the title's Continue object) and nine of the screens' dispatch and sub-state
functions matched (no test); six FUNCTIONAL with a test each (`docs/pc-card.md`, "T8: the screens in C"): `func_8005382C` (the text starter) 3,775,222 checks,
`func_80066764` (the card choice) 357,414, `func_8006689C` (the load screen) 3,257,253, `func_80065384` and `func_80065E08` (the save image's checksums) 527 and
9,424, `func_80067174` (the save screen) 4,928,472; 12,328,312 in all. Each compares all of `ps1ram` against its pre-image plus the expected changes, has a
stray-store control and complete literal-image rows; the checksum tests judge an independent unrolled model and 18 literal images whose words were computed
by running the original asm on synthetic formula data; `func_80066764` runs both its models from each literal row's pre-image; `func_80067174`'s save row takes
only the packed ring from the packer (pinned by a literal hash), every off-ring effect an explicit delta, and its step-10 rows load a literal image and its
refusals. Capped mutation runs (2 GiB, 60 s CPU, 90 s) on all six. The scripted path still stops at `main:func_800346AC`.
m7-card-t8f (lane 3, r1-r4): the Continue path past `func_80062368`. `func_80062368` (the Continue screen's sprite grid) and the message-window
handlers `Moji_cmd_8A_speed`, `Moji_cmd_8C_window_rect`, `Moji_cmd_93_sub`, `Moji_draw_93_sub` matched (no test); `func_8005AB78` (the message-window frame draw handler,
`MojiDrawFn`) FUNCTIONAL, 64,321 checks: 8 literal rows against complete images of all of `ps1ram` and of the scratchpad, a model transcribed from the asm in
its load/store order and checked against every literal row, 8,000 seeded cases with path counters, 9 flawed models, stray-store controls inside the slot,
outside every window and in the scratchpad, each through the real comparison and required to return the injected byte's exact offset; 43 rerun and 11 new
mutants of its C rejected, plus 4 of the shared comparison (`docs/pc-card.md`, "T8 follow-up"). The shared screen fixture (`screenfix.h`) now compares the
scratchpad too, and `func_80066764`'s literal rows compare it against a pre-image taken before each call: that test is 382,951 checks now. The Continue path
(START, DOWN, CROSS on the title) stops at `main:Moji_draw_A0_advance_x`; the scripted path still stops at `main:func_800346AC`.
m7-userpath11 (decomp lane, r1-r2): `main:func_800346AC` (2,060 bytes of asm, listed FUNCTIONAL-first by the user) FUNCTIONAL, 89,969 checks. The original
keeps one endpoint in its stack slots +8..+0xE from one call to the next of a `func_8003450C` pass (no callee in between); the C carries it as a third
parameter owned by the caller, zeroed at the pass start (the first call's stack residue is not reproduced; the measured paths never take the branch that
writes it: 0 of about 1.1 million calls over 40,000 passes on the PC, and of the calls a passive Redux probe saw before it ended). 46 literal rows, 5
hand-listed sequences of 13 calls on one stack, 32 flawed models (6 on the history, rejected by the sequences only), 11 stray-store controls over all of
`ps1ram` and the scratchpad with a restoration check, 30,000 seeded cases and 20,000 seeded sequences with path counters; 138 mutants, 123 rejected, 15 argued
equivalent (`docs/hard-ptrorder.md`). `st00` `func_80106584`, `func_801066D8`, `func_80104BE4` and `func_80105740` matched (no test). Since then **neither the user path
nor the scripted path stops within 40,000 passes**: the game stands in the first playable corridor (`Game_stage` 0, window `0x13`) with no input left.

m7-userpath12 (decomp lane, r1-r2): the **play path** (`docs/hard-ptrorder.md`, "The play path": the user path plus walking, the tutorial window, turning, the buster
and lock-on, ending in Game Over at about pass 6590 on Redux; 37 Redux moments, two identical runs) enters 107 asm game functions past pass 4400. Its first
stop, `main:func_8003CD4C` (984 bytes of asm, the turn-in-place action of an actor record), FUNCTIONAL, 60,441 checks: 85 literal rows, a model in the asm's
branch and access order, 18 flawed models, 13 stray-store controls over all of `ps1ram` and the scratchpad (the synthetic sine table's first, middle and
last byte among them; the table is in the initialised baseline and in the checked image), 30,000 seeded cases with path counters (18,926 rotated through the
table); the selected mutation set of 86, 82 rejected, 4 argued equivalent. Its callee `main:func_8003D124` (188 bytes) FUNCTIONAL, 60,166 checks: 26 literal
rows, 9 flawed models, 15 stray-store controls, 30,000 seeded cases (all rotating), the selected set of 42 mutants, 40 rejected, 2 equivalent.
`func_80040FA8`, `func_80041044`, `func_800410D4` and `func_80040380` matched (no test). The play path now stops at `main:func_8003F97C` (1,068 bytes, word 2
of the action table `D_80089FF8`, the walk/stand step); the user and scripted paths still reach 40,000 passes. Any asm stop over 1,000 bytes now goes
FUNCTIONAL-first (user, 2026-10-08).

m7-userpath13 (decomp lane, r1-r2): `main:func_8003F97C` (1,068 bytes of asm, the walk/stand step, word 2 of the action table `D_80089FF8`) FUNCTIONAL,
30,364 checks: 99 literal rows (every arm of the facing byte, every mask bit alone and in sets, edge vs held, the `+0xA` edges, `D_800C1B93`,
`func_80041044` hit and miss), a model in the asm's order over the real callees, 16 flawed models, 27 stray-store controls over all of `ps1ram` and the
scratchpad, 30,000 seeded cases with path counters; the selected mutation set of 82, 80 rejected, 2 argued equivalent (`docs/hard-ptrorder.md`). `func_800406DC`,
`func_8004030C`, `func_800404FC`, `func_800403D4` and `func_80040468` matched (no test). The play path now stops at `main:func_80049C54` (1,036 bytes, a
collision probe in `game_800485E4.c`, which the two lanes now share by function); the user and scripted paths still reach 40,000 passes.

m7-userpath14 (decomp lane, r1-r2): six functions of `game_800485E4.c` (the file is shared with lane 3 by function). FUNCTIONAL with their own
tests: `main:func_80049C54` (1,036 bytes, the collision probe that stopped the play path; 4,642 checks), `func_8005A874` (772 bytes; 138,764 checks, the
selected mutation set of 75, 70 rejected, 5 argued equivalent), `func_800557B8` (65,712 checks, 28 of 28 mutants rejected) and `func_800545C8` (96,313
checks, 37 of 37); `func_80053A08` and `Moji_cmd_8F_cd_load` matched. The play path now stops at `func_8005ACA8` (lane 3's, FUNCTIONAL on `lane3`, not yet
merged); the user and scripted paths reach 40,000 passes.

m7-card-t8h r3 (lane 3): `master` merged into `lane3` (the decomp lane's m7-userpath14 and the card work share `game_800485E4.c` by function). The one interaction:
`include/mojislot.h`'s `quad[8]` had become `u16` on `lane3` (the card background's loads are `lhu`), while `func_8005A874`'s compares need it signed: its asm
loads +0x8A and +0x92 with `lh` for the `slt` of states 1 and 2, every other access to +0x88..+0x96 there is `lhu` or `sh`, and `func_8005ACA8`/`func_8005AB78`
only feed halfword stores, where the signedness does not show. `quad` is `s16` again (the asm semantics of every user are the same; `make check` unchanged,
no matching function touches it); the other repurposed fields (`w74`, `b79`..`b7B`, `prim[7]`) are used by no function of the other lane. Merged tree:
145 test entries, 23,651,681 checks in all (`pc-functest: PASS`), 258 FUNCTIONAL functions (236 in main), 255 `#ifdef NON_MATCHING` blocks, 118 untested.
The play path now stops at `main:Moji_cmd_99_text_request` (100 bytes, called from `func_80053B40`, after pass 4700, during the `UP,100` walk); the Continue path (with and
without the second CROSS), the user path and the scripted path reach 20,000 / 40,000 / 9,000 passes without a stop. `make pc-san-test` needed its
`pc_functest` timeout raised: sanitized, the 145 functions take about 15 minutes (the old 900 s per program fired; the whole run passes in 1,038 s); `san_test.py` gives it four times the
per-program timeout.

m7-userpath15 (decomp lane, r1): the play path's stops from `Moji_cmd_99_text_request` on, six functions matched (`Moji_cmd_99_text_request`, `Moji_draw_89_color`, `Moji_cmd_A9_clear_bit16`,
`Moji_cmd_84_wait_stop` of `game_800485E4.c`; `func_800402C4`, `func_80040630` of `game_8003BE40.c`), no FUNCTIONAL function and no new test (145 entries /
23,651,681 checks as before). `Moji_cmd_A9_clear_bit16` needs its callee `func_80039E18` declared with a result to match (the permuter found it). The play path now
stops at `func_80041158` (132 B, `game_8003BE40.c`) with 8 of 21 presses down; the user, scripted and Continue paths still reach `frames 40000`.
`func_80039E18` (asm) is called by the matched `Moji_cmd_A9_clear_bit16`; it becomes a stop when the path enters that command.

m7-userpath16 (decomp lane, r1): six more of the play path's stops matched (`func_80041158`, `func_800405F4` of `game_8003BE40.c`; `func_8010673C`,
`func_8010226C`, `func_80102410` of the st00 overlay's `text.c`; `func_80036C50` of `game_8003450C.c`), no FUNCTIONAL function and no new test (145 entries /
23,651,681 checks as before). `func_80036C50` needs `u8` externs for the four id bytes `D_8009A306`... and a local `s8 one = 1`. The play path now stops at
`st00:func_80102600` (612 B) with 9 of 21 presses down (`UP,80` at pass 5500 is down; the display at the stop is the first corridor with the player, the HUD
and the yellow target machine); the user, scripted and Continue paths still reach `frames 40000`.

m7-userpath17 (decomp lane, r1-r2): the play path's stops from `st00:func_80102600` on. `st00:func_80102600`, `func_8003648C` and `func_80030628`
matched, `func_800364B0` (1,228 B) FUNCTIONAL with a `pc_functest` test. The test replaces `func_80030628`, `func_80033F04` and `func_80049C54` by recording
doubles through linker `--wrap` hooks (`src/pc/functest/wraps.{h,c}`; the hooks forward to the real function when unset; `func_80036D40`'s test uses them
too; a callee defined in its caller's translation unit takes lane 3's `FUNCTEST_DOUBLES` instead, as `func_800207F8` does). The doubles record both vectors
of the probe and whether it is called with one object twice, and the memory the record shows at entry (the flag byte `func_8005D4C0` stores before
`func_80030628`); the record and the actor record are parameters of a case, with the placements that overlap the helpers' storage (timer byte =
`D_800BBD84`, timer/height bytes = `D_800BBD96`); the model follows the asm's access order; scripted callee writes are in both expected images. 65 literal
rows; 8,000 baseline cases; all 50 flawed models rejected by the rows and by 800 cases per flawed model; 50 of 51 selected-set mutants of the production C
killed (the survivor, `(s16)` to `(u16)` into an `s16` parameter, is equivalent). `st00:func_80102600` has its own test (`st00_func_80102600`: the word at
actor record +0x368 is a 4-byte PS1 address, `func_80047228` is hooked; r1's host-pointer store fails it). With lane 3's T9a: 148 entries / 24,207,098
checks. The play path now stops at `pc_missing_lib: SetRotMatrix` (9 of 21 presses down): `func_80030628` calls `SetRotMatrix`, `SetTransMatrix` and
`RotTrans`, which had no HLE; the user, scripted and Continue paths still reach `frames 40000`.

m7-gtemat2 (decomp lane, r1): HLEs for `SetRotMatrix`, `SetTransMatrix`, `RotTrans` and `OuterProduct12`, measured with `make pc-gtemat` (1,955 cases of
the 12,923, every case equal to Redux's in the return, all 64 GTE registers and the buffers; contract rows in "libgte set-up and libsys"). The play path now
stops at `pc_missing_func: st00:func_801041B0` (708 B, 9 of 21 presses down); `catan` and `ccos` are the only library stubs left in the closure.

m7-userpath18 (decomp lane, r1-r2): `st00:func_801041B0`, `st00:func_8010388C`, `func_8003081C` and `func_8001E83C` matched, `func_80033F04` FUNCTIONAL (its
test `src/pc/functest/func_80033F04.c` places the vectors over the scratch storage it reads and writes; a `FUNCTEST_DOUBLES` entry with a `__real_` alias for its
hooked callers). The play path now ends at `pc_missing_lib: psyq_catan` (libgte's arctangent, called by the now matched `func_8001E83C`, the 12-bit heading of a
vector; 9 of 21 presses down); the user, scripted and Continue paths reach `frames 40000`. Next: an HLE for `catan`, measured on Redux with the libgte matrix probe
as `make pc-gtemat` did for `OuterProduct12`, then the next stop.

m7-catan (decomp lane, r1): HLEs for `catan` and `ccos`, the last two library stubs of the closure (`closure.py`: 0 library stubs). Both are CORDIC loops over
one table of arctangents (atan(2^-i) in 4096ths of a turn) that the library reads as words; found with a Read breakpoint over main's data section while the probe
stub called them, then fitted to the measured results (no library code read); the HLEs read the arctangent words from `ps1ram` at the data symbols
`D_80092B64` (`catan`) and `D_80092B4C` (`ccos`), as `rsin`/`rcos` read `D_80092348`: no copy of the library's data is in the repository (`docs/legal.md`;
the native tests place synthetic tables there, `make pc-gtemat` runs the real EXE); the contract rows are in "libgte set-up and libsys". `make pc-gtemat`: 29 functions,
102,864 cases, all `MATCH` (the `catan` plan is every 16-bit input, 74,639 cases; `ccos` three turns of angles, 15,302), peak memory 1.5 GB. The test of
`func_8004174C` used a stand-in `psyq_catan`; it now runs the real one (the model counts the nonzero arguments itself). The play path now stops at
`pc_missing_func: func_80031BEC` (184 B asm, 9 of 21 presses down); the user, scripted and Continue paths reach `frames 40000`. `make pc-san-test` PASS.

m7-userpath22 (decomp lane, r1): `func_8005D528` matched, `func_8003DC5C` (an 8-way phase `switch` of a player record) and `func_8004AC8C` (the speed-sign
helper of the player's hit/slide code) FUNCTIONAL with their tests (house rules: whole-RAM and scratchpad images, flawed asm-order models, seeded cases,
mutation runs). The play path now stops at `pc_missing_func: st00:func_8010F9F4` (660 B asm, a per-frame update of an st00 record; 12 of 21 presses down); the
user, scripted and Continue paths reach `frames 40000`. Next: `st00:func_8010F9F4` (a near-match is within 4 lines; otherwise FUNCTIONAL with a test), then
the next stop.

m7-userpath22 (decomp lane, r2): the review's two findings. `func_8003DC5C`'s phase-0 index is `8 * (s32)(s8)+0x112` (no left shift of a negative byte; a
shift-sanitizer build without `-fwrapv` of the function and its test passes, the old line stops it; the normal builds' `-fwrapv` hides that diagnostic). Its
test now observes the five helpers at their entry (`ft_obs_pre`/`ft_obs_post` in `src/pc/functest/wraps.c`; the four same-unit callees through `FUNCTEST_DOUBLES`
entries with `__real_` aliases, `func_8001A008` through its own `__wrap_`): ordered calls, every argument, the record window, the sound queue and its write pointer,
the scratchpad, the GTE and the rest of the RAM, against the asm-order model and a literal list per fixture row, plus change-then-restore controls on one input of
one real call (all rejected). `func_8004AC8C` is a leaf and needs no such boundary.

m7-userpath23 (decomp lane, r1): `st00:func_8010F9F4`, `func_80040764`, `func_80042734` and `func_80042F78` matched; `func_80035724` and `func_80031598` FUNCTIONAL with
tests (`FUNCTEST_FX_WRAPS` in `tools/pc/configure_pc.py` observes the two helpers of `func_80035724` at their entry). The play path now stops at `pc_missing_func: func_800437F8`
(660 B asm; 13 of 21 presses down); the user, scripted and Continue paths reach `frames 40000`. Next: `func_800437F8` (660 B: a near-match attempt, then FUNCTIONAL with a test),
then the next stop. `func_80031598` and its siblings `func_80031418`, `func_80031498`, `func_80031518` look like a -G0 part of `game_8001F23C.c`: a D1 gate for the user (`docs/hard-ptrorder.md`).

m7-userpath24 (decomp lane, r2 + r3): `func_800437F8` and `func_80043E78` matched; the D1 amendment (2026-10-11) is done: `src/main/pool_alloc.c` at `-G0` holds the four
pool allocators `func_80031418`, `func_80031498`, `func_80031518` and `func_80031598`, all MATCHING (their tests stay), the rest of the cut-out block is `game_80031618.c`
at `-G32`; `func_8003430C` FUNCTIONAL with a test (`func_8003430C` and `func_800341BC` match at `-G0`, which needs one more `-G0` file: a D1 gate for the user, `docs/hard-ptrorder.md`).
The play path now stops at `pc_missing_func: func_80043A8C` (876 B asm, a steering update of a moving record; a hand draft is 21 lines from a match, `docs/hard-ptrorder.md`; 13 of 21 presses down); the
user, scripted and Continue paths reach `frames 40000`. Next: `func_80043A8C` (the flag argument of `func_80043E00` and the `lhu` order), then the next stop.

m7-userpath25 (decomp lane, r1): the fifth D1 amendment (2026-10-11) is done: `src/main/nearobj_table.c` at `-G0` holds `func_800341BC` and `func_8003430C` (0x800341BC..0x8003450C), both
now MATCHING with their pc_functest tests kept as equivalence tests (`PS1_ORDER()` barriers and the new `PS1_RESIDUE()` keep the host build's order and the one unwritten halfword); the
rest of the old `game_800320B8.c` is `game_8003450C.c` at `-G32`. `func_80043A8C` matched (cross-jumped call tails, `docs/hard-ptrorder.md`), then `func_80037694`, `func_80049C24`, `func_80043E00`, `func_80044AEC`
and `func_80044BA0` (all MATCHING). The play path now stops at `pc_missing_func: func_8003EEC0` (712 B asm; 14 of 21 presses down); the user, scripted and Continue paths reach `frames 40000`.
Next: `func_8003EEC0` (a MATCHING try, FUNCTIONAL with a test if it does not match), then the next stop.

m7-userpath27 (decomp lane, r1): six more stops on the play path, from `func_80040224`: `func_80040224` (MATCHING), `func_800394AC` (316 B, FUNCTIONAL, test `func_800394AC.c`),
`func_8003D6DC` (248 B, FUNCTIONAL, test `func_8003D6DC.c`; `func_80042044` is now a `FUNCTEST_DOUBLES` entry with `ft_skip_func_80042044`), `func_8003FE1C`, `func_80041AB0` and
`func_80016798` (MATCHING). The play path now stops at `pc_missing_func: func_80016E90` (324 B asm; all 21 presses down); the user, scripted and Continue paths reach `frames 40000`.
Next: `func_80016E90`, then the next stops.
m7-userpath28 (decomp lane, r1): two stops on the play path, from `func_80016E90`: `func_80016E90` (324 B, FUNCTIONAL after the time box, test `func_80016E90.c`: 6 rows + 4000 cases, far-store controls, 18 flawed models; proposed name `Screen_curtain_draw`) and `func_80016DAC` (228 B, MATCHING by the permuter, renamed `Game_over_draw`: it draws the GAME OVER lettering). The play path now has no stop: all 21 presses down, `frames 40000` reached with no `pc_missing_func`; the last frames are a static GAME OVER screen. A proposed extension (START at pass 7000, CROSS at 7500 and 8000) restarts the stage's first corridor, and one more press at pass 20000 stops at `func_800426F8` (TRIANGLE, 60 B) or `func_80015FE8` (START, 376 B).
m7-userpath29 (decomp lane, r1): the extended play path (the 21 presses plus START at pass 7000 and CROSS at 7500 and 8000, which leave the GAME OVER screen: `docs/hard-ptrorder.md`, "The extended play path and its two variants") and its two variants from the idle first corridor (one press at pass 20000). The TRIANGLE variant: six stops converted, `func_800426F8`, `func_80042770`, `func_800433FC`, `func_800435F8`, `func_800434F0` MATCHING and `Nearobj_mask_clear` (40 B) FUNCTIONAL with `src/pc/functest/Nearobj_mask_clear.c` (it matches only at `-G0`: an open D1 gate, a new `-G0` file), and the variant now reaches `frames 30000` clean. The START variant stops at `func_80015FE8` (376 B, `game_800155A4.c`, `-G0`). Next stops after more presses: `R2` -> `func_80041EF4` (96 B), `SELECT` -> `func_80016528` (276 B).
Next: extend the press list as proposed in `docs/hard-ptrorder.md`, then `func_800426F8` and `func_80015FE8`.
m7-userpath30 (decomp lane, r1): the D1-approved `-G0` cut around `Nearobj_mask_clear` (three files: `game_8003450C.c` -G32, `game_8003545C.c` -G0, `game_800358F0.c` -G32; `docs/compiler.md`, "D1 amendment, 2026-10-12 (sixth)") and the three variants of the extended play path: `Nearobj_mask_clear`, `func_80015FE8` (START, main state 4), `func_80041EF4` (R2), `func_80016528` (SELECT, main state 7), `func_8005EBE4` and `func_8005EC34` (steps 1 and 2 of state 4) MATCHING. `func_80041EF4` is C in its caller's unit, so its test double moved to `FUNCTEST_DOUBLES`; `func_80035724` and `Nearobj_mask_clear` kept their tests. The extended path, the TRIANGLE variant, the user path and the Continue path reach `frames 40000` with no stop; START stops at `func_8005EC80` (96 B), R2 at `func_80042094` (192 B, one differing line from a permuter result: the recipe is in `docs/hard-ptrorder.md`, "The START, R2 and SELECT variants"), SELECT at `Map_view_update` (504 B).
Next: `func_80042094`, `func_8005EC80`, `Map_view_update`.
m7-userpath31 (decomp lane, r1): `master` (names2 renames) merged into `decomp` (one conflict, `config/symbols.us.main.txt`, both sides kept; tests that count main's C files and the -G0 files updated; 14 pytest failures after the merge were 11 stale `expected/` objects and those 3 tests). Five stops of the play path: `func_8005EC80` (START step), `Map_view_update` (SELECT, with its reset `Map_view_reset`), `Screen_fx_start` and `Map_backdrop_draw` MATCHING and `func_80042094` (R2) FUNCTIONAL with `src/pc/functest/func_80042094.c` (`func_80042094` and `func_80042154` moved to `FUNCTEST_DOUBLES`). The SELECT and R2 variants now reach `frames 40000` with no stop; START stops at `func_80061E0C` (540 B, the status strip: gauge, Zenny and play time; a near match in `docs/hard-ptrorder.md`). The extended path, the TRIANGLE variant, the user path and the Continue path are unchanged (no stop).
Next: `func_80061E0C`, then the stops after it on the START variant.
m7-userpath32 (decomp lane, r1): the START variant went through four stops, all FUNCTIONAL with a `pc_functest`: `func_80061E0C` (540 B, the START screen's status strip: gauge sprites, Zenny, play time), `func_80062028` (240 B, the number drawer), `func_8005B85C` (304 B, a message window's frame command step) and `func_800564C8` (144 B, the text-request draw command). `func_80062028` gained a forwarding double (a `FUNCTEST_DOUBLES` entry, C in the unit of its caller) and a new hook, `ft_hook_func_80062028` (it had no wrap before); `func_8005382C` moved from the generic wrap (`FUNCTEST_GEN_WRAPS`) to a forwarding double that keeps the generic hook kind `FTG_5382C`. pc-functest: 30,140,022 checks, 198 functions. The SELECT, R2, TRIANGLE and extended variants: no stop at `frames 40000`. START stops now at `func_800640F0` (540 B asm). m7-userpath32 r2 (review fixes): `func_8005B85C` keeps the asm's accesses around `D_80098A58` (the global is read once before the half-size stores and stored after them, each half-width and half-height at its own load point, `PS1_ORDER()` between them) and its test has three rows with the slot over the global; `func_80061E0C` and `func_80062028` build their tags only with `catPrim`/`setaddr`/`setlen`/`getaddr` (C6), and the tests' models and the double make tag words on local temporaries through the same accessors (`src/pc/functest/tagword.h`); `MojiCmdFn`/`MojiDrawFn` are in `include/mojislot.h` and the four tests assert their handlers (and the number drawer's hook) with `FT_SAME_TYPE`.
Next: `func_800640F0`, then the stops after it on the START variant.
m7-userpath33 (decomp lane, r1): master merged in (one conflict, `src/pc/functest/wraps.c`: master's `FTG_R(FTG_5382C, ...)` entry against this branch's `FUNCTEST_DOUBLES` double of `func_8005382C`; the double stays, master's comment wording is kept). Two START stops, both FUNCTIONAL with a `pc_functest`: `func_800640F0` (540 B, the effect handler that draws a table of sprites, proposed name `Fx_strip_draw`; `EffectRec` moved to `gamehelpers.h`) and `func_8005ECE0` (188 B, the START screen's second step; its C is 14 lines off only because the file merges two translation units' addressing of `D_80098A58`). START, SELECT, R2, TRIANGLE and extended: all 25 presses down, `frames 40000`, no stop.
m7-userpath33 r2 (review fixes): `func_800640F0` builds its tags through the libgpu accessors (C6) and walks `FxStripEntry` (C7, `gamehelpers.h`); `KindFn`, `StateStepFn` and the declaration of `func_8005ECE0` moved to `gamehelpers.h` and both tests assert their function against them (`FT_SAME_TYPE`), `hook_num` of the step test against `func_80062028`. The strip test: the record over the chain is reachable (the table word is cached), 3 literal overlap rows, a directed sweep (234), per-kind accepted counts asserted, the cached table-word / slot-byte / late table-word flawed models. The step test: the number drawer's stand-in changes the flags and the pad during the draw, the decision comes from the post-draw values, complete RAM and scratchpad images against literal expectations, a far-store control, a read-before-draw mutant killed.
Next: find the next stop with a longer press list past the idle first corridor, or the Continue path.
m7-userpath34 (decomp lane, r1): exploration past the idle first corridor (the buttons alone, the directions held 100 to 3000 frames, 260 random press sequences on the `short` and `full` prefixes; table and eleven named variants in `docs/hard-ptrorder.md`, "Past the idle first corridor"). Six functions: `func_80062490` (268 B, sounds after the SELECT map view closes), `func_800450B0` (192 B, state 0 of an effect record), `func_80060DB8` (172 B, START step that compares the snapshot with the world), `func_800435BC` (60 B), `func_8003CBF8` (340 B, action 1 of an actor record) MATCHING, and `st00:func_80102C9C` (804 B) FUNCTIONAL with `src/pc/functest/st00_func_80102C9C.c` (34 of 34 hand mutants killed; doubles for `func_80031BEC` and `func_80031824`). The UP and SELECT-TRIANGLE variants now reach `frames 40000`. A finding: the functions from `func_8005ECE0` on in `game_800485E4.c` read `D_80098A58` by `lui` where the file's first part uses `$gp` (the original unit boundary), so `func_8005ED9C`, `func_80060C70`, `func_800600CC`, `func_80060618` cannot match inside the single file; a unit cut (user decision, D1-style) would let them. The first PC build of `func_80060DB8` lacked the prototypes of `func_800423A0` and `func_800423C8` (pc-check caught it; fixed in the `[sym]` commit).
Next: the stops `func_8003D960`, `func_8003E224`, `func_80041F54`, `func_8003545C`, `st00:func_80103554`, `st00:func_80103654`, and the decision on the unit cut at `func_8005ECE0`.
m7-userpath35 (decomp lane, r1): the six stops of the named variants, `docs/hard-ptrorder.md` "The named-variant stops": `func_8003D960` (212 B, the side step of an actor record), `func_80041F54` (240 B, the pitch step by one button), `st00:func_80103554` (256 B) and `st00:func_80103654` (568 B), state handlers of two actor slots of the first stage, and `func_8003E224` (644 B, the six-phase leap step, matched with a permuter's `do { } while (0)`) all MATCHING; `func_8003545C` (132 B, the near-object slot taker, proposed name `Nearobj_slot_take`) FUNCTIONAL with `src/pc/functest/func_8003545C.c` (12 literal rows, 5,000 seeded cases, 11 flawed models, 22 far-store controls; it is a `FUNCTEST_DOUBLES` double now that it is C in its caller's unit). UP, SELECT-TRIANGLE, UP+R2 and CROSS+R1 reach `frames 40000`; the other variants stop at `func_8003FFB0` (264 B, START-RIGHT), `st00:func_8010324C` (776 B, st00-SQUARE and UP-TRIANGLE), `func_80045170` (200 B, st00-TRIANGLE) and the four START-screen functions behind the unit-cut decision.
Next: `func_8003FFB0`, `func_80045170`, `st00:func_8010324C`, and the decision on the unit cut at `func_8005ECE0`.
m7-userpath36 (decomp lane, r1): the START-screen group of the new `-G0` file `game_8005ECE0.c` and two more stops, `docs/hard-ptrorder.md` "The START-screen stops and three more": `func_80060C70` (328 B), `func_800600CC` (380 B), `func_8005ED9C` (1,140 B, the choice list), `func_8003FFB0` (264 B) and `func_80045170` (200 B) MATCHING; `func_80060618` (1,256 B) stays asm as a logged near match (14 differing lines); `st00:func_8010324C` (776 B) is FUNCTIONAL with the new test `st00_func_8010324C.c` (17 differing lines short of a match, 764 B against 776 B, score 565; an earlier 12-line form was not equivalent, `else if`; r2 of the review: unsigned shifts and wrapping sums, record views with the PS1-layout tag, `StgFn` in `st00_handlers.h`, 44 literal rows, 5,000 seeded cases, role names for the locals). START-RIGHT, START-SELECT and st00-TRIANGLE reach `frames 40000`; START-DOWN still stops at `func_80060618`, START-CROSS now at `Moji_cmd_AC_var_set` (68 B), L2+START at `func_800605DC` (60 B), st00-SQUARE at `st00:func_80103FAC` (204 B), UP-TRIANGLE at `func_80047228` (240 B).
Next: `func_800605DC`, `Moji_cmd_AC_var_set`, `st00:func_80103FAC`, `func_80047228`, the callees of `func_80060618` (`func_80060248`, `func_800602A4`, `func_80060EC0`, `func_80061840`), then `func_80060618`.
m7-userpath37 (decomp lane, r1): the next play-path stops and the START-DOWN step, `docs/hard-ptrorder.md` "The next play-path stops and the START-DOWN step": `func_800605DC` (60 B), `Moji_cmd_AC_var_set` (was `func_80055C80`, 68 B, the message-script command 0xAC), `st00:func_80103FAC` (204 B), `func_80047228` (240 B) and `func_80060248` (92 B) MATCHING; `func_80060618` (1,256 B, the START-DOWN step) FUNCTIONAL with the new test `func_80060618.c` (16 differing lines short, size equal, score 135; 68 literal rows, 35 flawed models, 12,000 seeded cases, 246,868 checks after the r2 fixes (234,651 in r1), 42 of 42 mutants killed in r1, the callee-input coverage extended in r2: state window through +0x37, a call-time sweep of all other RAM and the scratchpad, 11 transient-change controls, four rebuilt production mutants rejected; its callees `func_80063F28`, `Cd_enqueue_7_file`, `Screen_fx_start`, `func_8005C218`, `func_800602A4`, `func_80060EC0`, `func_80061840` are `FUNCTEST_GEN_WRAPS` doubles, `func_80060248` a `real` one). The test rule of the day (a functest compares the scratchpad too, with an injected-write control) is in `func_80060618.c` and was added to `st00_func_8010324C.c`. The userpath36 review fixes are r2 above. Variants: L2+START now stops at `func_8006147C` (452 B), START-CROSS at `Moji_cmd_DF_answer_list_clear` (56 B), START-DOWN at `func_80061840` (492 B), st00-SQUARE and UP-TRIANGLE at `func_80046B34` (1,028 B).
Next: `func_80061840`, `func_8006147C`, `Moji_cmd_DF_answer_list_clear`, `func_80046B34` (FUNCTIONAL-first), then `func_800602A4` and `func_80060EC0`.
m7-userpath38 (decomp lane, r1): the next START-screen and play-path stops, `docs/hard-ptrorder.md` "The next START-screen and play-path stops": `Moji_cmd_DF_answer_list_clear` (was `func_80058DB4`, 56 B, the message-script command 0xDF), `func_8006147C` (452 B), `func_80060EC0` (196 B), `func_80061840` (492 B) and `func_800602A4` (824 B) MATCHING (the last three `real` doubles in `func_80060618`'s test, which still passes with 246,868 checks), `func_80046B34` (1,028 B) FUNCTIONAL-first with the new test `func_80046B34.c` (14 literal rows, 12,000 seeded cases, 8 flawed models, 36,474 checks, 23 of 24 mutants killed, the 24th equivalent). Variants: START-CROSS now stops at `func_80058EA0` (120 B), START-DOWN at `func_80061C50` (444 B), L2+START at `func_80061A2C` (548 B), st00-SQUARE and UP-TRIANGLE at `func_8004602C` (376 B).
Next: `func_80061C50`, `func_80061A2C`, `func_80058EA0`, `func_8004602C`.
m7-userpath39 (decomp lane, r1; with the userpath38 review fixes in r2 form): the next stops of the four variants, `docs/hard-ptrorder.md` "The next START-screen and play-path stops (m7-userpath39 r1)": `func_8004602C` (376 B) and `func_800594CC` (100 B) MATCHING; `func_80061C50` (444 B), `func_80061A2C` (548 B), `func_80058EA0` (120 B) and `func_80058788` (112 B) FUNCTIONAL, each with its own test (the two cell draws share the engine `src/pc/functest/cellquad.h`; 2,224,953 / 2,489,386 / 6,032 / 6,032 checks; 84 hand mutants killed). After them: START-CROSS stops at `func_800592FC` (464 B), START-DOWN at `func_80058C28` (160 B), L2+START at `func_8005958C` (212 B), st00-SQUARE and UP-TRIANGLE at `func_80046F38` (528 B).
Next: `func_80058C28`, `func_8005958C`, `func_800592FC`, `func_80046F38`.

m7-userpath40 (decomp lane, r1): the next stops of the variants, `docs/hard-ptrorder.md` "The next START-screen and play-path stops (m7-userpath40 r1)": five MATCHING (`Moji_cmd_DA_call_if_flag`, `Moji_cmd_E1_call_by_scenario_list`, `Moji_cmd_DC_list_choice_answer`, `Moji_draw_DF_answer_list_build`, `Moji_draw_E1_call_by_scenario_list`, all of `game_800485E4.c`) and one FUNCTIONAL (`func_80046F38`, test `func_80046F38.c`, 3,029 checks, 15 hand mutants killed). The opcode of a message handler is the index of the slot that holds its address in the two overlapping tables (`D_8008A91C` commands, `D_8008AAC4` draw): (slot − base) / 4, e.g. (0x8008AC84 − 0x8008A91C) / 4 = 0xDA. The variants now stop at: START-CROSS `func_80058F18` (996 B), START-DOWN `func_800587F8` (756 B), L2+START none (reaches `frames 40000`), st00-SQUARE and UP-TRIANGLE `func_800461A4` (136 B). Main's acknowledged `.bss` list for `game_800485E4.c` lowered 269 to 267.
Next: `func_800461A4`, `func_800587F8`, `func_80058F18`.
m7-userpath41 (decomp lane, r1): the next stops of the variants, `docs/hard-ptrorder.md` "The next START-screen and play-path stops (m7-userpath41 r1)": four MATCHING (`func_800461A4`, `func_800469A4`, `Moji_draw_D7_choice_cursor`, `Moji_draw_DA_call_if_flag`) and two FUNCTIONAL (`func_80046A0C`, test `func_80046A0C.c`, 4,044 checks, 23 hand mutants killed; `func_80058F18`, test `func_80058F18.c`, 6,061 checks, 33 hand mutants, 32 killed and 1 equivalent). New double: `func_80043340` (`FTG_43340`). The variants now stop at: START-CROSS `func_80059530` (92 B), START-DOWN and L2+START none (reach `frames 40000`), st00-SQUARE and UP-TRIANGLE `func_8002B2C8` (892 B).
Next: `func_80059530`, `func_8002B2C8`.
m7-userpath42 (decomp lane, r1): the next stops of the variants, `docs/hard-ptrorder.md` "The next START-screen and play-path stops (m7-userpath42 r1)": five MATCHING (`func_80059530`, `func_80056558`, `func_80060E64`, `func_8004622C`, `func_8004B5CC`) and one FUNCTIONAL (`func_8002B2C8`, test `func_8002B2C8.c`, 3,061 checks, 31 hand mutants, 30 killed and 1 equivalent). New double: `func_8002B644` (`ft_hook_func_8002B644`, `FUNCTEST_FIXED_WRAPS`); `D_800C1B6B` is `s8[]` in all main files. The variants now stop at: START-CROSS, START-DOWN and L2+START none (reach `frames 40000`), st00-SQUARE `func_80046438` (400 B), UP-TRIANGLE `func_8002B644` (1,796 B).
Next: `func_80046438`, `func_8002B644`.
m7-userpath43 (decomp lane, r1): `docs/hard-ptrorder.md` "The next START-screen and play-path stops (m7-userpath43 r1)": two MATCHING (`func_80046438`, `func_800465C8`) and one FUNCTIONAL (`func_8002B644`, 1,796 B, test `func_8002B644.c`, 9,169 checks, 34 hand mutants all killed; now a `FUNCTEST_DOUBLES` entry with a strong definition in `wraps.c`). All five variants (START-CROSS, START-DOWN, L2+START, st00-SQUARE, UP-TRIANGLE) now reach `frames 40000` with every press down. Review fixes of m7-userpath42 (r2): the diagnostic loop of the `func_8002B2C8` test, the PS1-layout tag in `func_8004622C`.
Next: a new variant (other presses on the START screen or the play path after the first stage frame); `func_80043294` / `func_80043340` when a variant reaches them.
m7-userpath44 (decomp lane, r1): `docs/hard-ptrorder.md` "New input variants past the START screen and the first stage frame (m7-userpath44 r1)": three new variants (START-TRIANGLE, START-L2-CROSS, play UP+CIRCLE; they reach 2, 1 and 1 asm functions that the five old variants, which reach none, do not), found by two 300-run press sweeps. Four MATCHING (`func_80046890`, `func_8002D464`, `func_8003F7F0`, `func_8005F210`), two FUNCTIONAL (`func_8002BD48` with a test, 3,061 checks, 7 mutants killed; `func_8002C0C4`, 1,744 B, test `func_8002C0C4.c`, 9,169 checks, 8 mutants killed; now a `FUNCTEST_DOUBLES` entry) and `func_80043340` (MATCHING, no variant reaches it). Seven of the eight variants reach `frames 40000`; START-L2-CROSS stops at `func_8006430C`.
m7-userpath45 (decomp lane, r1): `docs/hard-ptrorder.md` "The next stops of the userpath44 variants, the spares and the handlers of `func_8005F210` (m7-userpath45 r1)": five MATCHING (`func_80060B00`, `Moji_cmd_AD_choice_toggle`, `Moji_draw_AD_choice_toggle_cursor`, `func_8003D7D4`, `func_8005FAE4`) and one FUNCTIONAL (`func_8006430C`, 1,040 B, test `func_8006430C.c`, 2,532 checks). The two spares are variants now (START-L1 and play V4). Measured by a gdb breakpoint on `func_8005F210`: no variant reaches a handler (step 3), but a late CROSS after DOWN/UP/LEFT presses in START-L2-CROSS reaches `func_8005F608` (choices 1 to 4), `func_8005FAE4` (5, 7, 13) and `func_8005F3D0` (0); choices 12 and 14 to 17 (`func_8005FBB4`, `func_8005FFBC`) were not reached. Nine of the ten variants reach `frames 40000`; START-L1 stops at `Moji_draw_AE_var_shade`.
Next: `Moji_draw_AE_var_shade` (START-L1, 88 B), `func_8005F3D0` (568 B) and `func_8005F608` (992 B) on the extended START-L2-CROSS; `func_80043294`; `func_8005FBB4` / `func_8005FFBC` only when a run reaches them.
m7-userpath46 (decomp lane, r1): `docs/hard-ptrorder.md` "The START list's other handlers, the scene-flag poke and the stop at `func_8005B98C` (m7-userpath46 r1)": five MATCHING (`Moji_draw_AE_var_shade` (was `func_800560D0`), `func_8005F3D0`, `func_8005F608`, `func_8005FFBC`, `func_8005FBB4`) and one FUNCTIONAL (`func_8005B98C`, the second copy of `func_8005A874`'s asm; `func_8005A874.c` now runs every case through both entries, 157,044 checks, a broken twin rejected). The START list is a grid of rows of 6 (DOWN adds 6 and wraps, LEFT / RIGHT step in the row), which is why choices 12 and 14 to 17 had not been reached; with them every handler of `func_8005F210` is C. All ten variants and five extensions of START-L2-CROSS reach `frames 40000` with every press down. `D_800B5260` / `D_800B521E` are scalars in `game_8005ECE0.c` now. Review follow-up of m7-userpath45: the record-base word view of `+0xB8` in `Moji_draw_96_choice_cursor`, `Moji_draw_D7_choice_cursor`, `func_80058F18`.
Next: `func_8005FDE4` (472 B asm; the poke run of `func_8005FBB4`); a new variant (no variant stops now); `func_80043294`.
m7-userpath47 (decomp lane, r1): `docs/hard-ptrorder.md` "The poke path of `func_8005FBB4`, the stage 5 / 6 timer callees and the start-mode sweep (m7-userpath47 r1)": `func_8005FDE4` MATCHING and the poke path walked to its end (`func_8003B5B4` FUNCTIONAL, 764 B, test `func_8003B5B4.c` 2,075 checks; its callees `func_8003B360`, `func_8003B8B0`, `func_8003BA58` MATCHING and `func_8003B540` FUNCTIONAL, test `func_8003B540.c` 6,009 checks; the run then aborts in `ps1_to_host(0x87654321)`, the original's deliberate crash store on a text request with key 0, an artifact of the forced state). A random-press sweep (1,000 runs, `MML_PC_MISSING=log`) found three variants, all on the START-screen prefix: `START-L2L1-DOWN` (`st00:func_80102AE0`, MATCHING), `START-R1-LEFTUP` (`st00:func_80102884`, MATCHING) and `START-SQUP-HOLD` (`func_8004678C`, 188 B, in `game_80043F34.c`, not converted this round). The 500 random runs from the FULL prefix found no stop in play. At the tip the 15 older variants and A, B reach `frames 40000` with every press down; C stops at `func_8004678C`.
Next: `func_8004678C` (variant `START-SQUP-HOLD`; `game_80043F34.c`); a scripted poke into play (a door, a talk, a menu opened in play) since random presses do not reach one.
m7-userpath48 (decomp lane, r1): `docs/hard-ptrorder.md` "The door, the SELECT menu and `func_8004678C` (m7-userpath48 r1)": six MATCHING: `func_8004678C` (variant `START-SQUP-HOLD` now runs on), `func_8001663C` and `func_800169AC` (main states 8 and 10, reached by `--state-at pass:9000 S SUB`) and the `st00` door object's states 2, 3 and 4 (`func_801126DC`, the user's stop; `func_801127A0`; `func_801128CC`), reached by a gdb poke of event 0x7B1 and the player's point at the first call of the door's state 1 for kind 17; `D_800C356E` / `D_800C356F` declared once for the main units (`include/stgreq_ids.h`). Stops now: the door poke ends at `st00:func_80112968` (44 B; then 7 more small asm functions in `text_80111718.c`), the state 8 poke at `func_8006259C` (64 B) and `func_800625DC` (508 B), which need FUNCTIONAL (the `$gp`-relative / absolute mix of `D_800987F0` / `D_800987F4`). All 18 named variants run to the frame limit with no stop; a real press script into the door was not found.
Next: `st00:func_80112968` and the door's later states; `func_8006259C`, `func_800625DC` (FUNCTIONAL-first, with `func_80062880`, `func_800627D8`); a real press script to the door (the user's presses); `func_80043294`.
m7-userpath49 (decomp lane, r1): `docs/hard-ptrorder.md` "The door's state 5, the scaling object and the state 8 stops (m7-userpath49 r1)": seven MATCHING in `src/ovl/st00/text_80111718.c` (`func_80112968`, the door's state 5; `func_80112994`, `func_801129D4`, `func_80112B28`, `func_80112AB4`, `func_80112AC0`, `func_80112AF4`, the scaling object of the kind-2 pool slot, reached by a SPAWN memory poke); the DOOR poke and the SPAWN poke now run to 20,000 frames with no stop. Review fixes of m7-userpath48 (r2): `func_80016798` / `func_800169AC` take `GameRec *`, `D_800C356E` / `D_800C356F` are `s8 []` in `include/stgreq_ids.h` (overlay follow-up list in hard-ptrorder.md), the door comments and names. No press route into the door (more tries recorded).
Next: `func_8006259C`, `func_800625DC` (state 8, `--state-at pass:9000 8 0`; FUNCTIONAL-first, semantics read in hard-ptrorder.md, with their asm callees `func_80062880`, `func_800627D8`); a real press route to the door (still not found); `func_80043294`.
m7-userpath50 (decomp lane, r1): `docs/hard-ptrorder.md` "The island map screen (main state 8) and the door's real trigger (m7-userpath50 r1)": main state 8 is the **island map** (a picture of the island with a blinking marker; pages turn with CROSS / R1 / RIGHT and L1 / LEFT, each turn queues the page's CD file; TRIANGLE / START / SELECT leave), identified from frame dumps of the PC build and by making each draw a no-op. `func_8006259C`, `func_800625DC` (86 mutants, 7 equivalent survivors) and `func_80062880` (73 mutants, 3 equivalent survivors) FUNCTIONAL with tests `func_800625DC.c` and `func_80062880.c`; `func_800627D8` MATCHING (renamed `Island_map_draw`); the two draws are `FUNCTEST_DOUBLES` since they are C in `func_800625DC`'s unit. The state-8 poke now runs to `frames 20000` / 30000 with no stop. The door's real trigger is the **CIRCLE button** (the gate `func_80051970` wants the player's edge word to meet the mask 0x2000; the game's own tutorial window says it): a teleport to the trigger and one CIRCLE press opens the door with no flag poke. The SPAWN poke aborts in the entry lookup's trap (a userpath49 misreading, corrected). All 18 variants, the DOOR poke and the state-8 poke run clean.
The user's stop at the second door (`func_800485E4`, the scene record's door-transition handler) reproduced by teleport + CIRCLE; `func_800485E4` and `func_80048620` MATCHING; the next stop is `func_80048704` (828 B). The user's recorded route (172 presses) runs on the PC with a locally raised press cap but diverges from Redux after the first door.
Next: `func_80048704`; the recorded route (`--press-file`); the SPAWN poke with a real class byte; `func_80043294`.
m7-userpath51 (decomp lane, r1): the second door goes on: `func_80048704` (phase 1 of the scene record's door transition, 828 B) and `func_80048A9C` (its fade wait) MATCHING, then the stops of the same run in st00: `func_801068A8` (the actor wrapper, MATCHING), `func_80106B10` (the state handler, 1080 B, FUNCTIONAL with `st00_func_80106B10.c`), `func_80106974` and `func_801074F0` (MATCHING); the six functions of the task are used. The run (teleport + CIRCLE at the second door) loads the destination (stage 0, entry 2, window 0x13, player (-256, -2, 6208)) and, with `func_801073A4` and `func_80115E70` MATCHING (Addendum 4), stops at `st00:func_80115EAC` (808 B asm): the area behind the door is not running yet. Addendum 2: `func_8003B5B4` is the eighth `-G0` file (`game_8003B5B4.c`, `docs/compiler.md`). See `docs/hard.md` "m7-userpath51".
Next: `st00:func_80115EAC` (808 B) and `func_801073F0` (152 B), then the handler's states 3 and 7 (`func_8005C150`, `func_80063BC8`); the recorded route (`--press-file`); the SPAWN poke with a real class byte; `func_80043294`.
m7-userpath52 (decomp lane, r1): the second door's area goes on: st00 `func_80115EAC` (808 B), `func_80115480`, `func_801155A4`, `func_801156C8`, `func_801161D4` (724 B) and `func_80116750` (696 B) MATCHING (the actor slot's init, three opcode handlers of `func_80114504`, a breakable object's handler, the key 0xA0 slot's handler). The run (teleport + CIRCLE at the second door) now stops at `main:func_8002D27C` (96 B) with the scene record at step 10; the six functions of the task are used. All 18 variants, the DOOR and state-8 pokes run to their frame limits. See `docs/hard.md` "m7-userpath52".
m7-userpath54 (decomp lane, r1): with `func_80048A40` merged, the second-door route runs on into the new area with no stop (`frames 20000`, player at (-256, -1, 6560)); a tutorial message box ("Use the X button to jump!") freezes the player until a `--press-file` recipe answers it (RIGHT,4 then CROSS,4 pairs from pass 14000), after which the player jumps, grabs the ledge, and reaches an upper hall and a corridor (y -385, z 9951). Converted on the way: `main:func_8003EB08` (864 B), `func_80040178` (172 B), `func_8003EE68` (88 B), `st00:func_8010A68C` (440 B) MATCHING and `st00:func_8010A844` (388 B) FUNCTIONAL with the test `st00_func_8010A844` (24,084 checks; 19 of 19 hand mutants killed). The next stop is `main:func_80049448` (40 B, a one-call wrapper of `func_80049470`, in `game_800485E4.c`, lane 3's file; a MATCHING patch is in `.team/`). All 18 variants, the DOOR, state-8 and second-door pokes unchanged. See `docs/hard.md` "m7-userpath54".
Next: `main:func_80049448` (patch in `.team/`) and `func_80049470`, then walking on past the corridor (z > 9951, reached by a jump); `st00:func_801073F0` (152 B), the door handler's states 3 and 7 (`func_8005C150`, `func_80063BC8`); the SPAWN poke with a real class byte; `func_80043294`.
m7-userpath56 (decomp lane, r1): six more state handlers of the +0x4E0 actor slot of st00, all MATCHING (`func_8010B4B0`, `func_8010B6C8`, `func_8010BED4`, `func_8010AD08`, `func_8010B1C0`, `func_8010BDF0`), found by 38 random-walk seeds past (-33, -385, 14543) (37 run stop-free to 70,000/100,000 frames; seed 26 stops at `st00:func_801164A8`, 432 B, recorded). The SPAWN poke with the stage table's own class byte (class 64, kind 2) is stop-free to `frames 40000`; the 18 variants, DOOR 17/18, state-8 and second-door pokes all reach their frame limits with every press down. `func_801073F0` and the door states 3/7 were not reached. Next: `st00:func_801164A8` (432 B); more walking past z = 14543 (`jump` profile, longer runs); a route to `func_801073F0` and the door states 3 and 7.
m7-userpath57 (decomp lane, r1): seed 26's stop `func_801164A8` and the states behind it (`func_80116658`, `func_8011668C`), `func_801073F0` and `func_8005C150` (the interactive-object handler's states 2 and 7, reached with a selection poke / a walk near the records: `docs/hard.md` "m7-userpath57"), and `func_80115DF4` (the user route plus a seeded walk): six MATCHING, plus the five userpath56 review fixes. Variants, DOOR/state-8/second-door/SPAWN pokes and seed 26 (stop-free to 200,000 frames) all run to their limits. The route tooling is kept in `.team/userpath-tools/`. Next: `st00:func_80105DEC` (576 B, `text_801053B8.c`, the user route's next stop); more user-route walks; a real selection of the two interactive records.
m7-userpath58 (decomp lane, r1): the return types of the st00 actor steps (`func_80105D10`, `func_80105DEC`, `func_80106800`: `s32`, `include/ovl/st00_actorstep.h`), `st00:func_80105DEC` (the user route's stop, MATCHING), then the user route plus the seeded walks (`ubatch.sh 5 40`) reached the message window's commands: `main:func_80061224`, `func_80059728` and `func_80056610` (MATCHING), `func_800566CC` and `func_800598C8` (FUNCTIONAL with `func_800566CC.c`, `func_800598C8.c`; hand mutants in the report). Seeds 5..40 are stop-free except 14, 35 and 40 (the last now clear). See `docs/hard-m7-userpath58.md`. Next: `main:func_80061320` (348 B, seed 14) and `main:func_8005A634` (548 B, seed 35), then more seeds (41..) past them.
m7-userpath59 (decomp lane, r1): the userpath58 review's two fixes, then the stops of seeds 14 and 35 (`main:func_80061320` MATCHING; `func_8005A634` FUNCTIONAL with `func_8005A634.c`), seeds 41..80 (`func_80060F84`, `func_80061064`, `func_80061144`, `st00:func_80115BD8`: MATCHING). See `docs/hard-m7-userpath59.md`. Seeds 14, 35, 41..96 are stop-free except seed 77 (`st00:func_80115C4C`, 88 B). Next: `st00:func_80115C4C`, seeds 97.. past it.
m7-userpath55 (decomp lane, r1): `main:func_80049448` (MATCHING) and `func_80049470` (764 B, FUNCTIONAL with `func_80049470.c`, 4,566 checks since the r2 review fixes: a nonzero preservation baseline outside the windows and zero-store controls) clear the stop of userpath54; the route then ran through the effect records of st00 (`func_80113EE0`, `func_80113F2C`, `func_80113FEC`, `func_80114370`, `func_80114168`, `func_80114170`) and the +0x4E0 slot (`func_8010A9C8`, `func_8010AE00`, `func_8010AFF8`, `func_8010C294`, `func_8010C070`: MATCHING; `func_8010C35C`, 628 B: FUNCTIONAL with `st00_func_8010C35C`, 84,227 checks, 66 of 68 hand mutants killed, 2 equivalent, 21 of 21 callee-input controls rejected (followed inputs included); the doubles capture what the callees read). The second-door route plus a seeded random walk now reaches `frames 100000` with all 520 presses down and no stop (player (-33, -385, 14543)). Three review fixes of userpath54 went in first (the `ObjHdr *` parameter of `func_8010A68C`, `s32` for `func_80049448`, the `StgRec *` twin declaration in the `st00_func_8010A844` test). See `docs/hard.md` "m7-userpath55".
Next: more walking beyond (-33, -385, 14543) with other recipes (the random walk is one seed); `st00:func_801073F0` (152 B) and the door states 3 and 7 (`func_8005C150`, `func_80063BC8`); the SPAWN poke with a real class byte; the matches of `func_80049470` and `func_8010C35C` (docs/hard.md).
m7-userpath26 (decomp lane, r1): six more stops on the play path, from `func_8003EEC0`: `func_8003EEC0` (712 B, one line off a match: FUNCTIONAL with `func_8003EEC0.c`; its seven callees are doubles
with one hook, `ft_hook_func_8003EEC0`, two of them as `FUNCTEST_DOUBLES` now that they are C in the caller's unit), `func_8003F224` (MATCHING), `func_80031268` and `func_8003129C` (MATCHING),
`func_8003F188` (FUNCTIONAL, 8 lines off, test `func_8003F188.c`; `ft_skip_func_80041DDC` lets its test run the observed `func_80041DDC` without the production body) and `func_80039630` (440 B,
FUNCTIONAL, test `func_80039630.c`, which found that the E4 word store must go through `D_800A39E0` so that the 16-byte copy cannot be reordered behind it). The play path now stops at
`pc_missing_func: func_80040224` (112 B asm; 14 of 21 presses down, `R2+SQUARE,10` at pass 6080 is the first undelivered); the user, scripted and Continue paths reach `frames 40000`.
Next: `func_80040224`, then the next stops.

M7 task 19 T9a (lane 3, m7-card-t9a r1-r3): `pc_game --save-at MOMENT INDEX --save-card NAME [--save-stage N]` makes a card with one save in
`build/pc/cards/` by running the game's own packer, sealer and card writer on the live state of a moment (only the stage byte forced); the Continue path on
that card (Load Data with a filled slot, the Yes/No question, the unpacker `func_80065AA8`) now runs in C up to `func_8001F9AC`. `func_800207F8`,
`Moji_cmd_D9_choice_answer`, `Moji_draw_DB_glyph_pos`, `func_80037594`, `func_80019918` matched, `func_80065AA8` FUNCTIONAL (146 entries / 23,653,626 checks); `pc_functest`'s
doubles of a function in its caller's translation unit are a functest-only `-fno-inline` copy of that unit, weakened (`FUNCTEST_DOUBLES`).
`docs/pc-card.md` 'T9a' has the recipe, the Redux order and the tiers.

M7 task 19 T9zt (lane 3, m7-card-t9zt r1): the stage object's damage states (poked near the limit, or to 1 hit point) and the defeat chain from the card route run in C through six
st05 functions (`func_8011C5D8`, `func_80102BDC`, `func_8012CEB8`, `func_8012CFDC`, `func_8012CC84` MATCHING; `func_8010301C` FUNCTIONAL, 28,547 checks). Two stops are left:
`st05:func_8012CD7C` (damage chain) and `main:func_80055BB0` (every random walk from the card route reaches it: a text-script command). `docs/pc-card.md` 'T9zt'.

M7 task 20 T9zu (lane 3, m7-card-t9zu r1): the text command `main:func_80055BB0` and the mode-2 chain's `st05:func_8012CD7C`, `func_80103744`, `func_801103D8`, `func_8011061C`, then `main:func_80053158` (the one walk that still stopped) run in C (six, all MATCHING). Sixteen random walks from the reference cards then ran 90,000 to 120,000 frames with no stop; mode 2 stops next at `st05:func_8010B8B0`. `docs/pc-card.md` 'T9zu'.
M7 task 20 T9zv (lane 3, m7-card-t9zv r1): the mode-2 chain `st05:func_8010B8B0`, `func_8010B9E4`, `func_8011070C`, `func_80102E3C`, `func_8010D5FC`, `Stg_player_in_front_box` run in C (six, all MATCHING). Mode 2 is clean for 60,000 frames on both seeds; 18 of 22 walks from the reference cards, the T9p cards, the SUPPORT route and the second door run clean; the others stop at `main:func_8003F3E8` (176 B) and `main:func_80057DB8` (60 B), and stage 3 at `st03:func_80102224`. `docs/pc-card.md` 'T9zv'.
M7 task 20 T9zw (lane 3, m7-card-t9zw r1): stage 3's first stops `st03:func_80102224`, `func_8010D7C4`, `main:Camera_translate` (the camera block becomes the struct `CamPos`) and `st03:func_80108EC0` run in C (four, all MATCHING); the T9zv review fixes are done (`docs/naming.md`). Stage 3 is clean for 90,000 frames on three of four jump-profile walks and 120,000 on one of four mix walks; the next stop is `st03:func_80100BF8` (724 B). Details and the stop chain: `docs/pc-card.md` "T9zw".

M7 task 20 T9zx (lane 3): st03 `func_80100BF8` (FUNCTIONAL, functest) and five spawn / handler functions (MATCHING) run in C; next stops `func_8011006C` (188 B), `func_8010263C` (1,920 B). `docs/pc-card.md` "T9zx".

**Not yet tested** (every FUNCTIONAL function but the 143 with a test: 118 of 261). Three numbers describe the FUNCTIONAL set and they are the same set counted
differently: 258 `#ifdef NON_MATCHING` blocks (`grep -c "^#ifdef NON_MATCHING"` over `src/main` and `src/ovl`); **261 FUNCTIONAL functions** (the original's function
symbols that `tools/progress.py` classifies FUNCTIONAL: 239 in main, 22 in the stage overlays, none in LOGO, SHL or SUPPORT), three more than the blocks because three
blocks define two (one of `game.c`, at `func_80013420`, one of `game_8001F23C.c` and one of `game_8003BE40.c`); and 239 is the main ones only (the ones `make nonmatching-check` compiles as C: the overlays are not compiled with
`-DNON_MATCHING` in that tree). The 149 with a test are 143 FUNCTIONAL functions (134 of main, nine of `st00`: `func_80117740`, `func_8011216C`, `func_80111718`, `func_80111810`, `func_80115B64`, `func_80115D38`, `func_801159F8`, `func_80112568`, `func_80104A08`), four MATCHING ones, `func_80040E00`, `func_80040E9C`, `st00:func_80111CD0` and `st00:func_80102600`, which have native
tests and are not subtracted below, and the two group entries `card_layer` and `card_pack` (MATCHING card functions, above); no tested FUNCTIONAL function has become MATCHING. Untested, by file
(functions): main: `game.c` 15, `game_80014AC0.c` 2, `game_800155A4.c` 4,
`game_80017618.c` 18, `game_8001F23C.c` 35, `game_800320B8.c` (now `actor_anim.c` and `game_8003450C.c`) 11, `game_80037534.c` 9, `game_8003BE40.c` 2, `game_800485E4.c` 8, `game_80064060.c` 1
(`game_80043F34.c` has none left); overlays: `st00` 6, `st01` 5, `st07` 2. Several have other evidence (the boot rungs' RAM comparison, `make nonmatching-check`'s
smoke), none a per-function equivalence test. The list is the FUNCTIONAL functions of `tools/progress.py`'s per-file classification (`classify_source`, with the
unit's cpp flags, with and without `-DNON_MATCHING`) minus the names `build/pc/pc_functest --list` prints; the blocks alone are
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
