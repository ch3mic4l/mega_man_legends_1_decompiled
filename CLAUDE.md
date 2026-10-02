# CLAUDE.md: Mega Man Legends decompilation

Matching decompilation of Mega Man Legends (PS1, NTSC-U SLUS-00603), later a native PC port.
Roadmap and architecture: `docs/PLAN.md`. Current state and next steps: `HANDOFF.md`.

## Golden rules
1. **Never commit game data.** No disc images, extracted files, generated asm, assets, RAM dumps or save
   states. No Sony SDK files, leaked material, or code/configs from `ChrisNonyminus/mml1` (it has no
   license; use it for facts only). See `docs/legal.md`. The hooks enforce this; never use `--no-verify`.
2. **Push only when the user asks.** `origin` is GitHub (`master` tracks `origin/master`); never push on
   your own initiative, and never force-push.
3. From M3 on, **`make check` must be green before every commit** (byte-identical rebuild).
4. **Stop and ask the user** at decision gates (`docs/PLAN.md`, "Decision gates") and before any `sudo`
   or other system change. The user runs `sudo` commands themselves.
5. The user's disc image `disks/us/MEGAMAN_LEGENDS.chd` is read-only. Never modify or delete it.

## Commands
| Command | What it does |
|---|---|
| `make` | `configure.py` (extracts the overlay payloads, unpacks the 205 archives, runs splat if its inputs changed, writes `build.ninja`) + `ninja -j8`: builds LOGO, `ROCK_NEO.EXE`, the 44 overlay payloads (`build/us/ovl/<id>.bin`) and the 205 `CDDATA/DAT` archives (`build/us/disc/CDDATA/DAT/<NAME>`) into `build/us/`. `configure.py --build-dir DIR` (default `build/us`) builds a second tree: everything under `DIR`, its own `DIR/build.ninja` (`ninja -f DIR/build.ninja`), links with a copy of splat's scripts rebased into `DIR` (`tools/ld_rebase.py`); `objdiff.json`, `expected` and `gprobe` stay with the default tree; in a non-default tree also `--shift-seed N`/`--shift-pads LIST`, `--shift-mode section\|object`, `--nonmatching` (`make shift`/`make nonmatching` below) |
| `make disc` | `make`, then `tools/disc/patch_image.py` writes the 2 EXEs + 205 built archives into a copy of `disks/us/MML.bin` at their original LBAs (EDC/ECC regenerated for every sector written) → `build/us/MML.{bin,cue}`. ~10 s, writes ~0.5 GB, so plain `make` skips it. Files must keep their size (gate D7) |
| `make check` | `make disc`, then `sha1sum -c --quiet config/check.us.sha1` (byte-identical rebuild: 2 EXEs + 44 overlay payloads + 205 archives) and `tools/disc/verify.py --bin build/us/MML.bin` (rebuilt image: full BIN and track 1 SHA-1; a mismatch names the differing sectors and files), the -G tripwire (below) and the shift census tripwire (`tools/absrefs.py --check --summary`, below; `docs/shift.md`). Prints only failures, then one summary line each |
| `make expected` | objdiff targets: `tools/expected.py` runs splat's `--make-full-disasm-for-code` per unit into `expected/split/<unit>/` (not `asm/`) and assembles one object per C file to `expected/us/…`, mirroring `build/us/…`; `configure.py` also writes `objdiff.json` (one unit per C object, progress categories `main` `logo` `ovl-stage` `ovl-shl` `ovl-sup`). ~15 s |
| `make report` | `objdiff-cli report generate` over `objdiff.json` → `build/us/report.json` (a still-`INCLUDE_ASM` function counts as unmatched: objdiff reads the `.NON_MATCHING` symbol) |
| `make progress` | `tools/progress.py`: functions and bytes per category by tier ASM / FUNCTIONAL / MATCHING (from the C sources; SDK excluded). Prints only; `make progress-record` also appends a dated row to `docs/progress.csv` |
| `make clean` | remove `build/us`, `expected/`, `build.ninja`, `objdiff.json` and the ninja logs (keeps `asm/` and the rest of `build/`) |
| `make setup` | git hooks, submodules, `.venv` (pyenv 3.14.3, pinned `requirements.txt`) |
| `make tools` | sha256-pinned downloads into `bin/` (`tools/fetch.py`, `tools/tools.lock`; includes the SDL3 source tarball for the PC build, unpacked to `bin/sdl3-src`, not built); builds dumpsxiso/mkpsxiso |
| `make extract` | CHD → `disks/us/MML.{bin,cue}`, verify, dumpsxiso → `extract/us/disc/` (+ `disc.xml` with LBAs) |
| `make verify` | re-check the BIN and extracted EXEs against `config/disc.us.yaml` |
| `make redux` | build PCSX-Redux + OpenBIOS from source into `bin/` (30–60 min, needs apt packages; `tools/build_redux.sh`, pins in `tools/redux.lock`; see `docs/emulator.md`) |
| `make smoke` | `make disc`, then `tools/smoke.py` boots `build/us/MML.cue` headless in PCSX-Redux (interpreter, `redux/boot_smoke.lua`): title → New Game menu → first stage → 450 live frames, no CPU exception, non-blank frame; prints one `smoke: PASS`/`FAIL <state> pc=sym+off ra=sym+off` line (exit 0/1, 2 = setup error). ~1–2 min, needs `make redux`, not part of `make check`; options (`--cue`, `--elf`, `--timeout`, `--screenshots DIR`, `--frames`): `docs/emulator.md`, "Boot smoke" |
| `make pc-check` | `tools/pc/pc_check.py`: host `gcc -m64 -fsyntax-only -DVERSION_PC -DNON_MATCHING -DM2CTX -funsigned-char -Wint-to-pointer-cast -Wpointer-to-int-cast -Werror` on every `src/**/*.c` except LOGO's and `src/pc/`'s (58 files; the unit's own `cpp` flags with `-DVERSION_PC`, `-undef`/`-nostdinc` dropped; `-DM2CTX` empties `INCLUDE_ASM`), then the lint: rules `addr` and `otmask` are textual over `src/**/*.c` and `include/**/*.h` (comments and strings stripped), `extern-ptr` is read from each unit's host `gcc -E` output by m2c's pycparser (exact includes and lexical scope, block-scope types included, per translation unit; `va_list` counts as a pointer; a site is a declaration, so two on one line count twice and a header's count once; a header no unit includes is parsed alone after `common.h`): rule `addr` (no `0x80xxxxxx`/`0x1F80xxxx` literal outside `include/memmap.h`), `otmask` (no `0xFFFFFF`/`0xFF000000` outside `include/psyq/libgpu.h`), `extern-ptr` (no `extern` data object whose type contains a pointer, incl. through a struct/union/typedef or an inline aggregate, unless listed in `config/pc_native_data.yaml`; function declarations and function typedefs are skipped, function-pointer objects are not). Today's sites are acknowledged as counts per rule/file/key in `config/pc_lint_acknowledged.yaml`: a new site fails, a removed one is a note (`--update` rewrites the list). One line per finding (`file:line: ...`), last line `pc-check: N files compile clean, lint: M sites acknowledged`; exit 0 / 1 findings / 2 setup error (needs a built tree: the unit configs read splat's output). ~3 s, 4 jobs (`-j N`); `--root DIR` checks a scratch tree, `--lint-only` skips the compile and needs no build (`tests/test_pc_check.py` uses it), `C_FILE ...` a subset. Not part of `make`, `make check` or `tools/ci_local.sh` |
| `make pc` | the native PC build, `docs/pc-port.md`: needs `make` and `make tools` first. `tools/pc/configure_pc.py` writes `build/pc/build.ninja` (host `gcc -m64`, the §2.7 flags, no `-DM2CTX`: `INCLUDE_ASM` is empty under `VERSION_PC`), then `nice -n 19 ninja -j3`: SDL3 3.4.16 static into `build/pc/sdl3/` (`tools/pc/build_sdl3.py`, CMake+Ninja, first time only, minutes), `build/pc/libgame.a` (the game objects) and `libpcrt.a` (`src/pc/**` runtime: address translation, `gpu/` the ordering-table walker and the software GPU `gpu_soft.c`, `psyq/` the Psy-Q HLE), `build/pc/syms.ld` (`tools/pc/gen_syms.py`: main's data symbols from `build/us/main.elf` as `PROVIDE(name = ps1ram + off)`, names and addresses only, a C-defined one dropped) and the test programs `build/pc/pc_selftest`, `build/pc/pc_gputest` and `build/pc/pc_gpusoft` (the last two without SDL3). `ninja -f build/pc/build.ninja libs` builds the archives and `syms.ld` without SDL3. Never part of `make`, `make check`, `make tools` or `tools/ci_local.sh`; the 3-job cap is deliberate (the machine froze on big parallel builds). Runtime: `ps1ram`/`g_scratch`/`ps1_to_host`/`ps1_from_host` (`src/pc/runtime/`; KSEG0+KSEG1 and the 0x2000-byte scratchpad, anything else aborts with a message), the arena script `arena.ld` (`ps1ram` then `.psxprim` ≤ 16 MiB, `PRIM_BUF`) |
| `make pc-test` | `make pc`, then `build/pc/pc_selftest`, `build/pc/pc_gputest`, then `build/pc/pc_gpusoft`: translation round trips and range errors (incl. the default `abort()`), a generated symbol equals `ps1_to_host`'s address, `PRIM_BUF` placement, SDL3 initialises headless (dummy drivers); the GPU test: `P_TAG`/link macros, `ClearOTag`/`ClearOTagR`/`DrawOTag` and the OT walker on synthetic tables in `PRIM_BUF` and `ps1ram`, the fatal paths; the software-GPU test (`src/pc/gpu/gpu_soft.c`, GP0/GP1, untextured and textured drawing, VRAM transfers, the libgpu HLE packets and environments; hand-derived pixels, every command's length, an OT scene and the TIM-textured `POLY_FT4` scene through `DrawOTag`; prints `pc-gpusoft: scene VRAM hash 0x...` and `pc-gpusoft: exit-test-1 scene VRAM hash 0x...` first). One summary line each `pc-selftest: PASS (...)`/`pc-gputest: PASS (...)`/`pc-gpusoft: PASS (...)` (`FAIL (...)`), exit 0/1. Tests of the generators and the runtime that need no SDL3: `tests/test_gen_syms.py`, `test_configure_pc.py`, `test_pc_runtime.py`, `test_pc_gpu.py`, `test_pc_gpusoft.py` |
| `make pc-vram` | the software GPU against PCSX-Redux (`docs/pc-port.md`, "Comparing with PCSX-Redux"; needs `make redux`): `tools/pc/configure_pc.py`, builds `build/pc/pc_gpusoft` (no SDL3), then `tools/pc/redux_vram.py`: `pc_gpusoft --export-scenes` writes 98 synthetic scenes (the part-1 OT and TIM scenes plus sweeps of every CHOICE, GPUREAD scenes and two probes: `src/pc/gpusoft/sweeps.c`) and gpu_soft's VRAM and GPUREAD words under `build/pc/vram/`; our own PS-X EXE (`tools/pc/redux/gpu_player.S`) plays each scene's GP0/GP1 words through the ports by psx-spx's ready-bit protocol (bit 26 before a command word only, bit 27 before each GPUREAD word) and reads VRAM back with GP0(C0h); everything it writes stays under `build/` (an outside `--out`/`--log` is exit 2); `redux/gpu_vram.lua` dumps it; one headless Redux (`-no-ui -interpreter -softgpu`, own process group, `nice -n 10`, timeout). gpu_soft follows psx-spx and copies Redux's measured behaviour only where psx-spx is silent (R4, R6, R9, R10, R14; user ruling 2026-10-02, `docs/pc-port.md`), so the differences left are Redux departing from psx-spx (or the inexact R9 fit), listed scene by scene with their R items, a reason and the pixel count in `config/pc_vram_acknowledged.yaml` (`--acknowledged FILE`; a malformed entry or a scene that does not exist is exit 2). Per scene `MATCH`, `ACK <name>: ... [R1: reason]` (listed difference) or `DIFF <name>: N px differ, bbox, max per-channel difference, mask-bit diffs` (and the GPUREAD words differing, with the guest's error; an unlisted difference, or a listed one whose pixel count changed, which the line says), plus a `note:` line for a listed scene that now matches (remove its entry); diff PNGs under `build/pc/vram/diff/` only; last line `pc-vram: N scenes, M match, K acknowledged, U unexpected (Redux <commit> -interpreter -softgpu)`; exit 0 every difference acknowledged / 1 an unacknowledged one / 2 setup error. ~70 s; no game data; not part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`. `--only SUBSTRING` runs a subset. Pure-Python parts: `tests/test_redux_vram.py` |
| `.venv/bin/python tools/pc/redux_libgpu.py [--exe main\|logo ...] [--only SUBSTRING ...] [--out DIR] [--timeout S] [--redux PATH] [--list]` | the original libgpu in PCSX-Redux, for the HLE (`docs/pc-port.md`, "libgpu HLE", "Measured record"; `docs/emulator.md`, "libgpu probe"; needs `make` and `make redux`): boots the built `build/us/ROCK_NEO.EXE` (`--exe main`, default) or `SLUS_006.03` (`logo`) headless (`-no-ui -interpreter`, own process group, `nice -n 10`, timeout), lets the EXE's crt0 run, then a stub of ours (`tools/pc/redux/libgpu_stub.{S,ld}`, assembled under `build/`) calls one **library function** per step with arguments from `make_steps` (~4600 steps, ~3 s) while `redux/libgpu_probe.lua` logs the GP0/GP1 port stores, the DMA2/DMA6 register stores with the CPU cycle counter, the linked list a started DMA2 walks, return values, cycles, memory dumps, and the real DMA2/DMA6 CHCR as the stub reads it (before and after the call, and in the wait between steps). Prints facts only (words, offsets, values; never RAM dumps, no game code is read or copied), the raw log goes to `build/pc/libgpu/<exe>.log` (kept for a failed run too); everything it writes stays under `build/` (an outside or unusable `--out`, an unusable scratch directory under `build/pc/libgpu-work`: exit 2). A wait for DMA 2/6 that expires fails the run (a `nowait` step skips the wait on purpose); the probe also fails if the stub's CHCR reads do not match its poll count (Read breakpoints on `0x1F8010A8`/`0x1F8010E8`) or if the `dma-duration` control does not show DMA2 busy then idle. Last line per EXE `== <exe>: PASS steps=N` or the failure (`FAIL`, `wall-clock timeout`, `Redux reported a CPU exception`, `the wait for DMA 2/6 expired`...); exit 0 / 1 a run failed / 2 setup error / 128+n a terminating signal. Not part of `make`, `make check`, `make pc-test` or `tools/ci_local.sh`; no `make` target. Pure-Python parts, the runner and the CLI with Redux mocked: `tests/test_redux_libgpu.py` |
| `.venv/bin/python tools/pc/datawalk.py (ARCHIVE ... \| --all) [--walks idx,ebd,hed,hd2,stg,mdt,pbd] [--census] [--callbacks [--elf FILE ...]] [--archive-dir DIR]` | the data-model survey and walker (`docs/pc-port.md`, "Data model"; formats in `docs/formats/idx.md`, `hed.md`, `stg.md`, `mdt.md`, `ebd.md`, `pbd.md`; needs `make extract`, nothing else; no make target: it is a survey, not a build step): loads an archive's type-0 chunks at their load addresses into a 2 MiB image (`size` bytes each) and prints per walked chunk `<archive> <KIND>@<addr> <node type>=<count> ... nodes=N fnv1a32=0x...` (the checksum: sorted distinct node RAM offsets as LE u32, 32-bit FNV-1a; definition in the tool's docstring and the doc), then `finding: ...` lines (a pointer leaving its range or off its grid, a sublist that does not tile, two chunks of an archive overlapping) and a last line `datawalk: A archives, W walks, N nodes, K findings, all-fnv1a32=0x...`; `--all` = every archive with a chunk of a walked kind (default walks idx,ebd: 157 archives); `--census` the per-class table of every address-like word by evidence level (confirmed / candidate / not-a-pointer key / unresolved; per instance and per distinct payload); `--callbacks` the function-entry and main-data-symbol survey in six representations with a decoy count (needs `make`'s ELF files: the default is main plus the 44 overlay ELFs and a missing one is exit 2; `--elf FILE ...` is a partial run, `--build-dir DIR`). The IDX and HED/HD2 walks also report the STG chunk's findings. Exit 0 / 1 a finding / 2 setup error. ~2 s (walks), ~20 s (`--census --callbacks`). Tests on synthetic chunks only: `tests/test_datawalk.py` |
| `make shift [MODE=object\|section] [SEED=N \| PADS=RO,TEXT,DATA,SDATA,BSS] [SHIFT_DIR=DIR]` | builds a tree (default `build/us-shift`, ~0.5 GB with its disc) where main is linked shifted: pads between its objects (`MODE=object`, default for a seed, SEED default 1) or sections (`MODE=section`, default for `PADS`; `0,0,0,0,0` = the normal link), absolute-symbol lists rebased, census sites patched, EXE keeps its size. `build/us` and `make check` are untouched. Details: `docs/shift.md` |
| `make shift-check` (same variables) | `make shift`, then count assertion (`shift.py check`: fixups = tree census = acknowledged list), the tree's disc, `tools/smoke.py` on it (needs `make redux`). Last line `PASS (count assertion, disc, smoke)` or `FAIL (<step>, exit N)`; ~1–2 min; not in `make check`. Failure guide: `docs/shift.md`, "Reading a failure" |
| `make nonmatching` / `make nonmatching-check` (`NONMATCHING_DIR`, default `build/us-nonmatching`; `SEED`/`PADS` add object-mode pads) | the same, but main is compiled with `-DNON_MATCHING` (every FUNCTIONAL function is C) and its layout comes from the code-size changes (`shift.py ld --nonmatching`); overlays and EXE keep their sizes. Today (no FUNCTIONAL function) it is the matching build's bytes. Details: `docs/shift.md`, "Non-matching build" |
| `.venv/bin/python tools/shift.py ld\|syms\|fixup\|place\|boundaries\|check` | the steps `make shift` runs, one subcommand each (derive the shifted link script and manifest; rebase the symbol lists; patch the census sites of a payload; check the link against the manifest; list references on an object boundary; the count assertion). Errors are `shift <cmd>: ...` on stderr, exit 1. Run by `configure.py`'s edges, by hand only to debug: `docs/shift.md` |
| `make hygiene` | run the hygiene check over every tracked file |
| `.venv/bin/python tools/diff.py <func>` | per-function diff, built vs expected object (asm-differ on unlinked objects, unit found from the name; `ninja` first or `-m`; a stale object per `ninja -n` is exit 2; trailing nops and symbol size count): plain listing of the differing lines, last line `diff: <func> (<unit>): MATCH` or `N differing lines`; exit 0 match, 1 difference, 2 error; `--unit` if the name is in several units, `--full`, `--watch`; `-G N` compiles the file at that `-G` into a scratch object and diffs that (`diff.py func_X -G 64`, no build touched; verdict `diff: func_X (main/game) at -G64: MATCH`) |
| `.venv/bin/python tools/gprobe.py [--summary] [--source FILE [--unit main]]` | the `-G` tripwire (`docs/compiler.md`, "-G for the main EXE"): compares each main C file's normal `-G32` object with its `-G64` twin (`ninja gprobe` builds them into `build/us/gprobe/`), per MATCHING function (code bytes, relocations), per defined data symbol (section, size) and per allocated data section (size, contents, relocations: catches unnamed data such as a string literal). Silent when all agree; else one line per difference (functions, symbols, sections), exit 1. `make check` runs it; acknowledge a settled finding under `g_probe_acknowledged` in `config/compilers.yaml` (name + one-line note; a section is `<unit>:<section>`, e.g. `main/game:.sdata`). `--source FILE` compiles a scratch file at both `-G` values and compares (ad hoc) |
| `.venv/bin/python tools/absrefs.py [--json [-o FILE]] [--check [--summary]] [--update] [--extra-object FILE] [--build-dir DIR [--shift-manifest M [--splat Y]]] [--unit ID]` | the shift census and tripwire (`docs/shift.md`; `--build-dir`/`--shift-manifest` census a shifted tree, classifying targets on the original layout; `--unit` limits the scan, not with `--check`/`--update`): over the built objects of `build/us/` (main + the 44 overlays; LOGO not scanned) counts every reference that would **not** follow a shift of main: **abs-sym** (relocation against a symbol with a fixed address from splat's `*.undefined*` lists), **abs-sym-cross** (one whose implicit addend takes it to another class/section than the symbol: the list rebase cannot repair it; an undeterminable addend counts), **word** (unrelocated address-valued data word), **lui** / **lui-only** / **lui-mixed** / **lui-conflict** (an unrelocated `lui` and its partners, each partner classified and counted as one reference; a lone `lui`; a half-relocated group; partners needing different repairs, always a failure until acknowledged; a partner may sit in a branch delay slot and be at any distance while its register is live; a live register at a section's end counts as `unresolved`), **lo-literal** (a literal low half under a relocated high half; its target is read from the linked ELF through the map, `unresolved` = counted as main when the link is unavailable), **jump** (unrelocated `j`/`jal`), **gp-literal**; targets in main are classed rodata/text/data/sdata/bss, those in overlay windows or hardware are reported apart. Default: a table per kind and segment. `--json`: every site (object, section, offset, linked address, kind, target) for `shift.py fixup`. `--check`: the tripwire against `config/shift_acknowledged.us.yaml` (counts per unit/object/category, never values): fails (exit 1, one line per difference) when a count is higher than listed or an unlisted object/category appears; a count that fell is a note (lower the list). `make check` runs it (~3 s). When it fires: symbolize the reference, or `--update` and review the list's diff; a number that only looks like an address goes under `not_address` in the list, bound to its kind, instructions, partner offsets and every partner's literal target (a different site at that coordinate fails; a site with a relocated/unresolved partner can't be listed). Exit 2 = no build / missing or malformed list |
| `.venv/bin/python tools/next.py [--segment main\|logo\|ovl-stage\|ovl-shl\|ovl-sup\|<unit>] [-n N] [--explain] [--json] [--all]` | the N best still-`INCLUDE_ASM` functions to decompile next (default `main`, 10): score = size (leaf favoured) + callees already C + callers + `tools/dupes.py` copies (cached in `build/us/next/dupes.json`) + `config/roadmap.us.yaml` tier + finishing a TU; weights at the top of the script. Functions that cannot match yet (jump table at 4 mod 8 of its file's `.rodata`; string or const data of a `-G` file behind one of that file's `INCLUDE_RODATA` blobs: `docs/rodata.md`, need the blob in C; main's `.text` is 13 files `src/main/game*.c` since T8, table in `docs/rodata.md`) are left out, and so are the functions logged as `### func_X` headings in `docs/hard.md`; `--all` lists both marked (`BLOCKED`, `HARD`). `--explain` shows every factor |
| `.venv/bin/python tools/decompile.py <func> [--unit NAME] [--write] [m2c opts]` | m2c for one function (unit found like `tools/diff.py`; `--target mipsel-gcc-c`, the unit's context, any `INCLUDE_RODATA`/`*.rodata.s` file it needs and, in overlays, the data `.s` with its `jtbl_*`; LOGO/main tables are already in the function's `.s`): prints the C. `--write` replaces exactly that function's `INCLUDE_ASM` line with it plus the `extern`s m2c reports (made valid C, none repeated); refuses if the function isn't `INCLUDE_ASM`'d in its file, is inside `NON_MATCHING`, or is there twice. Warns on `M2C_*`, `?` types and jump tables. Raw m2c: expect to add structs and fix types by hand |
| `.venv/bin/python tools/m2ctx.py <c file>` | the m2c/permuter context: the C file through the unit's own `cpp` flags plus `-DM2CTX`, cleaned (no linemarkers, function bodies → prototypes) → `build/us/ctx/<unit>.ctx.c` (`decompile.py` builds it itself) |
| `tools/permute.sh <func> [--unit NAME] [--time 30m] [--prepare] [permuter opts]` | decomp-permuter for a near-match C function (unit found like `tools/diff.py`; refuses a still-`INCLUDE_ASM` function): `import.py` builds `build/us/permute/<func>/nonmatchings/<func>[-N]/` (`base.c` = the function's C + context, `target.o` = its original code from `make expected`'s full disassembly (`expected/split/`, so `make expected` first), assembled and checked against the expected object, `compile.sh` = the unit's own pipeline from `configure.cc_stages`) and runs `permuter.py` with **`-j3` under `nice -n 10`** unless `-j N` is given (`--stop-on-zero` etc. pass through; `--time` is the wrapper's: `tools/permute_guard.py`, a supervisor leading the permuter's process group, SIGINTs the whole group and SIGKILLs what is left 15 s later, also when the wrapper dies). Best result: `output-<score>-<n>/source.c`; the run ends by naming it. A function that already MATCHes starts at score 0. `-J` (permuter@home) is refused: it uploads game code. Docs in `tools/permute.py` |
| `tools/ci_local.sh [--rev REV] [--dir DIR] [--keep]` | reproducibility check (`docs/PLAN.md` rule 7; **a milestone closes only after it passes**): `git worktree add --detach` of `REV` (default `HEAD`, uncommitted changes are not tested) outside the repo (default `~/.cache/mml-ci/<sha>-<time>`), the CHD symlinked in (the only input from this tree), then `make setup` → `tools` → `extract` → `make` → `make check` → `make hygiene` → `git status --porcelain --untracked-files=all` succeeds and is empty, each under `nice -n 10`, stopping at the first failure. Needs the CHD and network (submodule clones, pip, pinned downloads); ~2 GB, ~2 min here (setup/tools are network-bound); no `make redux`/`smoke`. One line per step, logs in `<dir>.logs/`, last line `PASS (...) in Ns, worktree removed|kept: …` / `FAIL (<step>, exit N), log: …, worktree kept: …` / `FAIL (cleanup: <operation>), …` (the cleanup runs with INT/TERM ignored; the line names the failed operation and reports the observed state: directory and `git worktree list`); exit 0 / 1 (a step or the cleanup failed) / 2 (usage, precondition) / 130 (interrupt); the worktree is removed on a pass unless `--keep`, kept on failure |
| `tools/team.sh` | (re)start the Herdr coder/reviewer panes; `--background` to detach (used by the `SessionStart` hook) |
| `tools/await.sh <file> <regex> [agent]` | orchestrator: wait (in the background) for a worker's `.team/` report file (see `docs/team.md`) |

## Environment
- Run project Python as `.venv/bin/python`, the `tools/*.py` commands too (`.venv/bin/python tools/next.py`):
  their `env python3` shebang would start system Python, which is not used and lacks the dependencies.
- MIPS tools: `mipsel-linux-gnu-{cpp,as,ld,objdump}` from apt. Do **not** install `gcc-mipsel-linux-gnu`
  (it conflicts with `gcc-multilib`). The PC build is 64-bit (`gcc -m64`, host toolchain); no i386 or multiarch
  package is installed or needed (user decision 2026-10-01: the NVIDIA 64-bit stack stays untouched).
- PS1 compilers: `bin/gcc-<ver>/cc1` (old-gcc 0.17: 2.7.2-psx, 2.7.2-cdk, 2.6.3-psx, 2.8.1-psx).
- Put temporary files in the session scratchpad, never in the repo.
- `dumpsxiso` warns about a 15,900-sector gap at the end of the disc. That is expected: it is the
  `ZNULL.DAT` padding (15,750 zero sectors) plus the 150-sector pregap.

## Directory map
`config/` versioned configs and hashes · `docs/` plan, findings, formats · `include/`, `src/` C code
(from M3) · `tools/` scripts and pinned submodules · `redux/` PCSX-Redux Lua scripts (boot smoke) · `tests/` ·
gitignored: `disks/ extract/ bin/ asm/ assets/ build/ expected/ .venv/`

## Key facts (US)
These come from exploration. M1 scripts must re-derive them; fix this list when one is disproved.
- `SLUS_006.03` is `LOGO.EXE`: plays `CAPCOM20.STR`, then `LoadExec("cdrom:\ROCK_NEO.EXE;1")`. crt0 sets
  gp = 0x80059B14, but LOGO's game code makes no gp-relative accesses (suggests `-G0`).
- `ROCK_NEO.EXE` (main game): loads at 0x80010000; crt0 entry 0x80068000; **gp = 0x80097864 = start
  of `.sdata`** (all gp accesses are positive offsets). Library `.text` envelope 0x80067FF8–0x800806C8,
  but 0x800680bc–0x80069038 inside it is game code the linker placed between two library objects (each
  function classified with its own evidence; `docs/psyq.md`, "Game code inside the envelope"); every
  library whose version resolves is Psy-Q 4.0 (a few stay ambiguous; several LIBSND objects are a
  different build from the 4.0 snapshot; `docs/psyq.md`). LOGO links its own
  library `.text` 0x80012624–0x8001D3B4 (`psyq_detect` matches only to 0x8001D2C8; two SPU functions at
  0x8001D2C8 and 0x8001D2E4 are code it missed), including LIBPRESS for `.STR` playback. LOGO's layout is
  `.rodata` 0x80010000, game `.text` 0x800107E8, library `.text` 0x80012624, `.data` 0x8001D3B4, `.sdata`
  0x80059B14, then a zero tail to 0x8005A000 (`docs/exe-layout.md`). LIBGS is not detected
  in either EXE (identification is incomplete; see `docs/psyq.md`).
- 44 unique overlay code payloads live inside `CDDATA/DAT/*.BIN` archives: 31 stage (0x80100000),
  12 arm-weapon "SHL" (0x800D8800), 1 SUPPORT (0x801D8000).
- Archive chunk header (0x800 bytes): +0x0 type, +0x4 size, **+0x8 sector count including the header
  (step by this)**, +0xC load address, +0x40 original path.
- File table: 248 × `{lba, size, first4}` at 0x80082CD0. The game reads files by LBA, so a rebuilt disc
  must keep every LBA.
- Globals: `Player_work` 0x800B51B0 (0x5F4), `Game_work` 0x800C1B10 (0x210), `Sce_flag` 0x800BE378,
  `Moji_work` 0x800BB6B8, `Scene_work` 0x800C4C48.

## Compiler (gate D1 decided 2026-09-28; evidence in `docs/compiler.md`, values in `config/compilers.yaml`)
Same cc1, unsigned char and aspsx 2.56 in every unit. `-G`: main **32 (provisional; 64 not ruled out)**, except
`src/main/game_80017618.c`, a per-file **`-G0`** override (`files:` in `config/compilers.yaml`, D1 amendment
2026-09-30; resolve a file's settings with `configure.unit_compiler(compilers, unit, source)`, never the unit's `g`
or `opt`; a `files:` entry may also set `opt`, cc1 flags replacing the unit's `-O2`, unused today);
overlays and LOGO 0. maspsx must be given the same `-G` explicitly (it defaults to 0 and does not inherit
cc1's); the final `as` is always `-G0`. In the pipeline, `<g>` is that value (main 32, overlays/LOGO 0).
`make setup` also applies our maspsx patch (`tools/maspsx-patches/`; small `.extern` objects go
gp-relative; `make maspsx-patch` alone).
```
mipsel-linux-gnu-cpp -undef -nostdinc -Iinclude -DVERSION_US   # + -DMASPSX_INCLUDE_ASM_HACK when <g> != 0 (main)
 | bin/gcc-2.7.2-psx/cc1 -O2 -G<g> -funsigned-char -quiet -mcpu=3000 -fpeephole
     -ffunction-cse -fpcc-struct-return -fcommon -fverbose-asm -fgnu-linker -mgas -msoft-float -gcoff
 | .venv/bin/python tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G<g>
 | mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -Iinclude
```

## Conventions
- **Names:** Capcom names attested by TCRF's published source excerpts when the match is certain
  (`Sce_flag_test`, `Sound_call`, `MojiTaskExec2`, `Cd_read_comb`; `PL_WORK`, `EM_WORK`, `EVE_WORK`).
  Otherwise use Capcom style `Subsys_verb_noun`. Defaults: `func_`, `D_`, `jtbl_`. Types `sint8`…`uint32`
  with `s8`…`u32` aliases. Cite name sources in `docs/naming.md`.
- **Function tiers:** ASM (`INCLUDE_ASM`) → FUNCTIONAL (`#ifdef NON_MATCHING`, compiled by the PC build
  only, needs an equivalence test) → MATCHING (plain C).
- **Portability (from M4):** GTE only via `include/gte.h`; scratchpad only via `SCRATCHPAD(off)`; fixed
  addresses only via `include/memmap.h`; ordering tables/primitives only via classic libgpu macros;
  `VERSION_PC` code only in `src/pc/` or at `PC_HOOK()` sites.
- **PC portability (from M6; `include/ps1ptr.h`, `include/psyq/libc.h` and `make pc-check` exist, `PS1_LAYOUT`, `NATIVE_ONLY` and
  `BUF_PTR()` are planned, `docs/PLAN.md` §2.7):** the PC build is x86-64 with real pointers, so new C follows C1–C8. **C1** an address read verbatim from
  disc/EXE is a `u32` field, followed with `PS1_P(T, v)` (plain cast on the PS1). **C2** a struct the game creates
  may hold `T *`. **C3** layout contract per object: `PS1_LAYOUT(Type, size)` for `ps1ram`-backed types,
  `NATIVE_ONLY(Type)` for natively defined ones. **C4** libc through `include/psyq/libc.h`, not hand declarations.
  **C5** no literal `0x80…`/`0x1F8…` address in `src/**` outside `include/memmap.h` (`MEMMAP_PTR`, `SCRATCHPAD`,
  `BUF_PTR()`). **C6** ordering-table/primitive link math only via the `libgpu.h` macros (`addPrim`, `setaddr`,
  `getaddr`, `termPrim`, `nextPrim`). **C7** no byte-offset arithmetic across record boundaries in new C; type the
  record, or tag it `/* PS1-layout */`. **C8** an `extern` whose type contains a pointer needs a native definition
  (list in `config/pc_native_data.yaml`). None of this may change PS1 codegen: `make check` stays the proof, and
  `make pc-check` proves the PC side (compile, plus a lint for C5/C8 and the OT masks; today's sites are in
  `config/pc_lint_acknowledged.yaml`).
- **Per-function loop (from M4):** `.venv/bin/python tools/next.py` → `.venv/bin/python tools/decompile.py` →
  `ninja && .venv/bin/python tools/diff.py` → `tools/permute.sh` (near-matches only) → `make check` → commit.
  Time box: 45 min plus 30 min permuter, then make it FUNCTIONAL (if the PC build needs it now)
  or log it in `docs/hard.md` and move on.
  `tools/diff.py` can't see `.rodata` layout drift (per-function, unlinked objects): after any function that
  carries rodata (jump table, string, const data) becomes C, `make check` must pass before the commit.

## Commits
- Small and focused: one function, or up to 5 trivial ones from one unit. Renames, struct work and
  tooling each go in separate commits.
- Subject prefixes: `[main] [logo] [st05] [shl] [sup] [sym] [tools] [docs]`.

## Sessions
- Start: `/pickup` (reads `HANDOFF.md`), then `make verify` (plus `make check` from M3 on).
- Parallel sessions: one git worktree per claimed unit; record claims in `docs/claims.md`.
- End: update `HANDOFF.md` (done / state / next 3 actions / questions), first archiving the previous
  one as `handoffs/HANDOFF-<YYYY-MM-DD-HHMM>.md`. `HANDOFF.md` and `handoffs/` are local and
  gitignored; never commit them. They must never contain asm or game bytes.

## Agent team (Herdr)
Inside Herdr, three roles share this repo: **mml-orchestrator** (you, talking to the user and
delegating), **mml-coder** (Claude Sonnet 5.5, high effort — implements), and **mml-reviewer** (Codex
`gpt-6-astra`, high effort — reviews, never edits or commits). A `SessionStart` hook runs
`tools/team.sh --background` on startup and `/clear`, which (re)creates fresh coder/reviewer panes
automatically; set `MML_TEAM=0` to skip it, or run `tools/team.sh` by hand to restart the team. It
logs to `${XDG_CACHE_HOME:-$HOME/.cache}/mml-team.log`. Launch the orchestrator with
`claude -n "MML Orchestrator"`; `/rc` comes for free from the user-level `remoteControlAtStartup`
setting (project settings only honor `false`, so this is set in `~/.claude/settings.json`, not here).
The user may also run a hand-launched fourth pane, `mml-automater`; the script never closes it (it
refuses to even from the orphan and cleanup paths) and, when it is in our tab, lays the four panes out
as an equal 2×2 grid (orchestrator | coder over automater | reviewer), else the 3-pane layout.
The hook can't set the session name or `/rc` itself, which is why the orchestrator is launched by
hand. As orchestrator: send all coding tasks to `mml-coder` and every diff to `mml-reviewer` before
committing — see `docs/team.md` for the roles and the review loop. If your own pane is named
`mml-coder`, `mml-reviewer` or `mml-automater` (the authoritative check — a Herdr restart restores pane
names but not per-pane env, so `MML_ROLE` is only ever a hint; see `docs/team.md`), you are not the
orchestrator: read `docs/team.md` and don't start the team.

**Automater role.** `mml-automater` is a Claude session that drives the orchestrator pane via `herdr`
(load the `herdr` skill; target by pane ID, since the `mml-orchestrator` agent name vanishes on `/clear`).
It does no coding, committing or pushing. When the orchestrator reports "done" (a task or batch), it:
1. prompts the orchestrator to do the end-of-session handoff (`HANDOFF.md`, archive the old one) and waits
   for "handoff done";
2. sends `/clear` to the orchestrator's pane (the `SessionStart` hook recreates the coder/reviewer panes);
3. runs `/pickup` there with the instruction to start the next task from `HANDOFF.md`.
