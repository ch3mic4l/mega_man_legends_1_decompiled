# Mega Man Legends (PS1, US): Matching Decompilation and Native PC Port Plan

## Context

**Goal.** You own Mega Man Legends as `/home/chris/MML1/MEGAMAN_LEGENDS.chd`, no longer have a PlayStation, and want to play it **natively on PC without an emulator**. No native port of the PS1 version exists. This project:

1. rebuilds the game's code as C that compiles back to a **byte-identical** copy (a "matching decomp");
2. compiles that same C for Linux (Windows later). The game's graphics, sound and levels are read at runtime from your own disc image.

**Your decisions**
- **Strategy: matching first, plus an escape hatch.** Byte-identical C is the source of truth. A few stubborn functions may temporarily use "functional" C that only the PC build compiles.
- **Repo: local git only.** `/home/chris/MML1` is already a git repo with no commits, and `origin` points to `github.com/ch3mic4l/mega_man_legends_1`. **Nothing is pushed** unless you ask. The repo must never hold game bytes, so it can be published later.
- **Scope.** US disc (SLUS-00603) first. The config layout is version-aware so JP/EU can be added later. Linux x86-64 first, then Windows.

**Prior art we won't build on**
- **ChrisNonyminus/mml1** stopped in 2023 and has no license. We use it only for facts (addresses, formats), never copy its code.
- **Existing native builds.** *Mega Man 64 Recompiled* is a native build of the N64 version of this game. It runs on Linux and needs an N64 ROM. An early AI-built recompilation of the EU PS1 disc also exists. Neither is a readable source decomp of the PS1 version.

### What exploration already established (all findings were made read-only)

| Area | Finding |
|---|---|
| Disc | **Intact US dump.**<br>• Data track 1 SHA-1 `904489e2e8d06e1c44e60d8925329f9472b2d037` equals Redump's track 1.<br>• The zeroed 3:30 tail is `ZNULL.DAT` padding, which Redump lists as the "audio" track 2. There's no real CD audio.<br>• Full .bin SHA-1 `83b32539693059743cf0b57bf77a0ee94730f88d`. |
| Boot EXE | `SLUS_006.03` is the logo program `LOGO.EXE`.<br>• It plays `CAPCOM20.STR`, then calls `LoadExec("cdrom:\ROCK_NEO.EXE;1")`.<br>• About 30 game functions; the rest is Sony library code.<br>• SHA-1 `888039c5…`. |
| Main EXE | `ROCK_NEO.EXE` is 825,344 bytes and loads at 0x80010000 (entry point 0x80068000).<br>• About 1,100 game functions plus about 510 library functions.<br>• `gp` = 0x80097864, which is where `.sdata` starts. There are 689 gp-relative accesses, all by game code, so the main game was compiled with a nonzero `-G`; gate D1 chose `-G32`, provisional (`docs/compiler.md`).<br>• SHA-1 `ffc08fd2…`. |
| SDK/compiler | Every Psy-Q library stamp reads **4.0**, so the leading candidate is **gcc-2.7.2-psx + ASPSX 2.56** (same as the Mega Man X4 decomp).<br>• Every division has ASPSX-style `break` traps, so maspsx needs `--expand-div`. |
| Overlays | **44 unique code payloads** in `CDDATA/DAT/*.BIN` archives:<br>• 31 stage overlays at 0x80100000 (the B/C file variants share code);<br>• 12 arm-weapon "SHL" overlays at 0x800D8800;<br>• 1 SUPPORT overlay at 0x801D8000.<br>About 7,500 functions in total. None use gp-relative data, so they were compiled with `-G0`. |
| Archives | Each archive is a chain of chunks, and each chunk has a 0x800-byte header:<br>• +0x0 type<br>• +0x4 size<br>• **+0x8 total sector count (step by this)**<br>• +0xC load address<br>• +0x40 original path<br>Only 28 of the 205 archives parse cleanly so far, so there are more format variants. |
| Data | Data chunks (IDX/HED/HD2/STG/MDT/EBD/PBD/MSG) are pre-linked at fixed RAM addresses and hold 308,722 address-like 32-bit words (255,528 in the 412 distinct payloads; 19,555 of them in the 51 code overlays, which are linked natively on the PC). Classified by evidence level (`docs/pc-data-model.md`, "Data model"), non-overlay words per instance: **56,408 confirmed pointers** (structural tests that can reject them: 27,054 into the archive's STG chunk, 29,354 into their own chunk: STG, the first MDT run and the 136 EBD header slots that equal the end of the header), **203,695 candidates** (EBD/PBD interior words a reachability walk reaches, STG record-array words that pass a stride test, typed positions without an independent target test, among them 6,421 EBD header slots; reachable is not proven), 60 key fields that are not pointers, **29,004 unresolved** (colour pairs and constants by appearance; no decoded field or consumer says so). No confirmed pointer targets the main EXE or an overlay's code; 8,169 unresolved words land in the resident image by value, so the question stays open until consumer code or a PCSX-Redux trace settles it. A load-time pointer fix-up cannot tell pointers from constants by value alone; this supports translate-at-access (D10; see §2.7). |
| Files | ROCK_NEO holds a 248-entry file table `{lba,size,first4}` at 0x80082CD0. The game reads files by **hardcoded disc position (LBA)**, so a rebuilt disc must keep every file position. |
| Code traits | 770 GTE (the PS1 3D math coprocessor) ops, about 1,850 scratchpad (the PS1's 1 KB fast RAM) accesses, 24-bit ordering-table link math, and no direct hardware I/O. |
| Names | There are no symbol files anywhere. TCRF has published leftover source that gives real names: `Sce_flag_test`, `Sound_call`, `MojiTaskExec2`, `Cd_read_comb`, `PL_WORK`, `EM_WORK`, `EVE_WORK`, `sint32`… Leaked material is never used. |
| Machine | Ryzen 9 3900X (24 threads), 31 GiB RAM, 686 GB free, docker, SDL2 dev packages.<br>• **Missing:** the MIPS binutils, ninja, chdman, python3-venv, old-gcc, maspsx, splat, objdiff, and any PS1 emulator (for tests).<br>• `gcc-multilib` conflicts with `gcc-*-mipsel`, so only the mipsel **binutils and cpp** are installed. |

---

## Part 1: Exploration and requirements

### 1.1 Requirements and definition of done

- **REQ-1 Matching.** Every commit rebuilds these byte-identically:
  - both EXEs;
  - all 44 overlay payloads;
  - all 205 DAT archives;
  - disc track 1.

  `make check` verifies this.
- **REQ-2 Hygiene.** Git never contains any of these, so the repo stays publishable as-is:
  - game bytes: code, asm, assets, RAM dumps, save states;
  - Sony SDK files;
  - leaked material;
  - mml1 code.
- **REQ-3 Reproducible.** A fresh clone plus your disc builds with pinned tools: `make setup tools extract && make && make check`.
- **REQ-4 Tiers.** Every game function is in exactly one tier: **ASM**, **FUNCTIONAL** or **MATCHING**. Progress is reported per segment and tier, with library code excluded.
- **REQ-5 Escape hatch.** FUNCTIONAL C sits behind `#ifdef NON_MATCHING`, which only the PC build and test builds define. Each FUNCTIONAL function needs an equivalence test.
- **REQ-6 Port.**
  - An x86-64 Linux binary (real 8-byte pointers) that reads your disc image at runtime.
  - Built from the same C sources as the PS1 build; platform code only in `src/pc/` or at marked `PC_HOOK()` sites; code that
    reads data stored on the disc keeps the disc's 32-bit layout and follows stored addresses with `PS1_P()`.
- **REQ-7 Agent-operable.**
  - `CLAUDE.md` holds the rules.
  - `HANDOFF.md` holds session state.
  - Every recurring action is a script.
- **Project done** when:
  - at least 99% of game functions are MATCHING and the rest are FUNCTIONAL with tests;
  - the PC build plays the whole game natively (no MIPS interpreter exists).

### 1.2 Toolchain setup (M0; you run the `sudo` lines)

```bash
sudo apt install -y binutils-mipsel-linux-gnu cpp-mipsel-linux-gnu ninja-build mame-tools \
                    libfuse2t64 gdb-multiarch
# Ubuntu 26.04 has no cpp-mipsel-linux-gnu: install cpp-12 instead (configure.CPP falls back to it)
~/.pyenv/versions/3.14.3/bin/python3 -m venv .venv && .venv/bin/pip install -r requirements.txt   # your pyenv 3.14.3
git submodule update --init   # tools/maspsx, asm-differ, decomp-permuter, mkpsxiso
make tools                    # tools/fetch.py → bin/, sha256-pinned in tools/tools.lock
```

- **`requirements.txt`:**
  - splat: `splat64[mips]>=0.50,<1.0`, `spimdisasm`, `rabbitizer`
  - decompiling: `m2c` (git, pinned), `pycparser`
  - build and parsing: `ninja_syntax`, `mapfile_parser`, `pyelftools`, `pyyaml`
  - asm-differ dependencies
  - testing: `unicorn`, `pytest`
- **`fetch.py`** downloads:
  - old-gcc 0.17: `gcc-2.7.2-psx` (primary), `2.7.2-cdk`, `2.6.3-psx`, `2.8.1-psx`;
  - objdiff-cli and the objdiff GUI 3.8.x.
- **`make redux`** builds PCSX-Redux from source (with OpenBIOS, so no Sony BIOS is needed for
  tests) instead of using the AppImage (the user's decision, 2026-09-25); see `docs/emulator.md`.
- **Optional:** JDK + Ghidra + ghidra_psx_ldr, for browsing by hand.
- **M6:** SDL3 (release-3.4.16) is built 64-bit and static from a pinned, sha256-verified tarball (`sdl3-src` in `tools/tools.lock`; `make tools` unpacks it to `bin/sdl3-src`, `make pc` builds it, niced and with at most 16 jobs (12 until 2026-10-22), into `build/pc/sdl3/`; `tools/pc/build_sdl3.py`). It builds from the amd64 development packages already installed, so there is no apt step; the optional `libpipewire-0.3-dev libxtst-dev` (3 new packages, 0 removed, simulated) is a note in `docs/pc-port.md`, not a requirement. No i386/multiarch package is used (user decision, 2026-10-01).

### 1.3 Disc extraction and verification

```bash
mkdir -p disks/us && mv MEGAMAN_LEGENDS.chd disks/us/ && chmod a-w disks/us/MEGAMAN_LEGENDS.chd
chdman extractcd -i disks/us/MEGAMAN_LEGENDS.chd -o disks/us/MML.cue -ob disks/us/MML.bin
.venv/bin/python tools/disc/verify.py --version us     # expectations in config/disc.us.yaml
dumpsxiso -x extract/us/disc -s extract/us/disc.xml disks/us/MML.bin
```

`verify.py` checks:
- the full .bin SHA-1;
- the track-1 prefix SHA-1 (`904489e2…`);
- that the tail is all zeros;
- both EXE SHA-1s.

### 1.4 Recon tasks

Each task produces a committed script plus a doc, and must reproduce the findings above.

1. **`tools/exeinfo.py` → `docs/exe-layout.md`.** Section layout, gp, and where the libraries start. Its output seeds the splat configs.
2. **`tools/psyq_detect.py` + `tools/psyq_sigs.py`.** Uses the lab313ru/psx_psyq_signatures data, downloaded into `bin/`.
   - Outputs: `config/symbols.us.{main,logo}.psyq.txt` and `docs/psyq.md`.
   - `docs/psyq.md` lists the libraries linked in and every library function that game code calls, including whether it uses libgs or libpress. That list sizes the PC shim.
3. **`tools/mmlarc.py unpack|pack|verify`.** Handles each chunk type until **all 205 archives round-trip byte-identically**. Documented in `docs/formats/archive.md`.
4. **`tools/inventory.py` → `config/overlays.us.yaml`.** Records each of the 44 units:
   - id, kind, vram and size;
   - SHA-1;
   - which archives use it;
   - the kind of entry table.

   Also writes `docs/memory-map.md`.
5. **`tools/dupes.py` → `docs/dupes.md`** (after the first split). Finds functions duplicated across the main EXE and overlays by hashing opcodes with relocations masked.
6. **Boot and load flow → `docs/boot-flow.md`.** Trace in order:
   - LOGO → `LoadExec`;
   - crt0: clear BSS, set gp, `InitHeap`, then `main`;
   - the file loader (through cross-references to 0x80082CD0, probably `Cd_read_comb`);
   - the chunk walker;
   - the overlay entry tables.

   Then a PCSX-Redux Lua trace of the loader while you play about an hour produces `docs/stages.md`, which maps each STxx file to a named area in gameplay order.

### 1.5 Compiler-pinning experiment (M2)

- **Harness.** `tools/compiler_matrix.py` compiles a 24-function corpus under each combination of settings. It compares each function's code with relocations masked, and writes a CSV.
- **Corpus.** (As completed: 10 main-EXE, 6 overlay and 8 LOGO functions. No high-register-pressure
  candidate reached an exact match, and the GTE path was not established or tested to completion.
  See `docs/compiler.md` §5.)
  - Main-EXE functions, chosen to exercise specific compiler behaviour:
    - leaf arithmetic, loops, and a jump-table switch;
    - signed division;
    - gp-relative char/short access;
    - more than 4 arguments;
    - heavy struct use and high register pressure;
    - GTE use (planned coverage; not part of the completed corpus) and unsigned-char comparisons.
  - 6 overlay functions (`-G0`).
  - LOGO game functions (`-G0`).
- **Matrix.** `*` marks the leading candidate before the experiment. **Outcome (gate D1, decided
  2026-09-28): see `docs/compiler.md`.** All three units use cc1 2.7.2-psx, unsigned char and aspsx 2.56;
  `-G` is 32 for main (provisional; 64 not ruled out) and 0 for overlays and LOGO. The leading `-G8`
  did not survive: 24/24 needs `-G` >= 16.
  - cc1: {**2.7.2-psx***, 2.7.2-cdk, 2.6.3-psx, 2.8.1-psx}
  - `--aspsx-version`: {**2.56***, 2.34, 2.67, 2.77}
  - `-G`: {**8***, 4, 0, 16, 24, 32, 64} for main; 0 for overlays (16–64 added 2026-09-28: `tools/gpscan.py` found objects larger than 8 bytes reached through `$gp`)
  - char signedness: `-funsigned-char`* or not
  - Fixed: `-O2`.
  - Base flags: `-quiet -mcpu=3000 -fpeephole -ffunction-cse -fpcc-struct-return -fcommon -fverbose-asm -fgnu-linker -mgas -msoft-float -gcoff`.
- **Decision rule.**
  - Adopt the configuration with the most matches if it matches at least 90% of the corpus.
  - If a subset only matches under another configuration, add a per-unit override in `config/compilers.yaml` and record the evidence.
  - Break ties using maspsx's table of known differences between ASPSX versions.
  - Record the result in `docs/compiler.md`.
  - Use no assembly post-processing hacks.

### 1.6 Legal hygiene

- **`.gitignore`:**
  - directories: `disks/ extract/ asm/ assets/ build/ expected/ bin/ .venv/`;
  - game data: `*.chd *.bin *.BIN *.EXE *.cue *.iso *.XA *.STR *.tim *.vab *.sep *.mcd *.sstate`;
  - generated files: `build.ninja objdiff.json`.
- **Hooks** in `.githooks/`, enabled with `git config core.hooksPath .githooks`. Both run `tools/check_hygiene.py`:
  - **pre-commit** rejects staged files under ignored directories, files over 512 KB, binaries, `.s` files outside `tools/`/`tests/`, the "PS-X EXE" magic bytes, and large numeric data blobs.
  - **pre-push** runs the same check on everything being pushed, so a later push can't leak game data.
- **Headers.** `include/psyq/*.h` are written by us from public docs (psx-spx) and observed usage. Library code stays INCLUDE_ASM.
- **Tools** (maspsx, asm-differ, permuter, mkpsxiso) are pinned git submodules, never copied into the repo. Downloaded tools are sha256-pinned in `tools/tools.lock`; the SDL3 source for the PC build is the `sdl3-src` entry there (M6). No third-party PS1 SDK reimplementation (psyz) is used at all (`docs/legal.md`).
- **Names from TCRF source** may be used for naming and types, cited in `docs/naming.md`, never pasted.
- **Project license:** [MIT](../LICENSE), decided 2026-11-28. See the [scope and publishing checks](legal.md#publishing).

---

## Part 2: Architecture design

### 2.1 Repo layout

```
CLAUDE.md README.md HANDOFF.md Makefile configure.py requirements.txt .gitignore .githooks/
config/   disc.us.yaml check.us.sha1 compilers.yaml overlays.us.yaml pc_native_data.yaml pc_lint_acknowledged.yaml
          splat.us.{logo,main}.yaml  splat.us.ovl.<id>.yaml (x44, generated)
          symbols.us.{logo,main}.txt symbols.us.{logo,main}.psyq.txt symbols.us.ovl.<id>.txt
include/  common.h include_asm.h gte.h memmap.h version.h psyq/*.h game/*.h pc/*.h
          ps1ptr.h  formats/ (PS1-layout accessors) (planned, M6)
src/      logo/ main/ ovl/<id>/ ovl/common/ pc/{runtime,gpu,gte,cd,psyq}/
tools/    (submodules) maspsx asm-differ decomp-permuter mkpsxiso
          disc/ pc/{pc_check.py,configure_pc.py,gen_syms.py,build_sdl3.py} pc/closure.py (planned, M7) pc/{redux_ramhash.py,ramhash_compare.py} equiv/ redux/*.lua mmlarc.py inventory.py psyq_*.py compiler_matrix.py
          gen_ovl_yaml.py psxexe.py m2ctx.py decompile.py diff.py permute.sh next.py
          progress.py expected.py dupes.py check_hygiene.py fetch.py tools.lock
docs/     PLAN.md exe-layout.md memory-map.md boot-flow.md stages.md psyq.md compiler.md naming.md
          formats/ dupes.md roadmap.md hard.md claims.md pc-port.md legal.md progress.csv
tests/
disks/ extract/ asm/ assets/ build/ expected/ bin/      ← gitignored
```

### 2.2 PS1 matching build

- **Build generation.** `configure.py` (using `ninja_syntax`) generates `build.ninja` and `objdiff.json` from `config/` and `src/`.
- **Make targets.** `make` wraps: `setup tools extract [all] check progress expected shift nonmatching disc run pc run-pc clean`.
- **C pipeline** (per-unit overrides come from `compilers.yaml`):

  ```
  mipsel-linux-gnu-cpp -undef -nostdinc -Iinclude -Iinclude/psyq -DVERSION_US $in
   | bin/gcc-2.7.2-psx/cc1 -O2 -G<g> -funsigned-char <base flags>      # <g>: main 32, overlays/LOGO 0
   | tools/maspsx/maspsx.py --aspsx-version=2.56 --expand-div -G<g>    # same <g>; maspsx defaults to 0
   | mipsel-linux-gnu-as -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -Iinclude -o $out
  ```

  Units with a non-zero `<g>` (main) also pass `-DMASPSX_INCLUDE_ASM_HACK` to cpp, which switches `include/include_asm.h` to
  maspsx's wrapper-function form of `INCLUDE_ASM` and `INCLUDE_RODATA` (cc1 otherwise moves every function after the data, and a top-level `__asm__` ahead of every function body).

  `-Iinclude` on `as` is needed because the generated `.s` files and `include/include_asm.h` `.include "macro.inc"`; it does not affect the output. The link-unit list lives in `config/units.us.yaml` (exe, splat yaml, `compilers.yaml` unit, entry symbol, header region/sp); `configure.py` is table-driven over it. Each C object's depfile merges cpp's and `as --MD`'s (`tools/mergedeps.py`), so editing an included `.s` or `.inc` rebuilds the C file; `build.ninja` regenerates whenever a splat input changes.

- **gp units (main; `-G32`, provisional).**
  - Use splat's `include_asm_macro_style: maspsx_hack`.
  - `_gp` must equal the start of `.sdata` (0x80097864), not start+0x7FF0.
  - open-spyro (gcc 2.7.2, `-G8`, ASPSX 2.56) is a working pipeline reference; it does not share our `-G`.
- **Linking.**
  - `mipsel-linux-gnu-ld -nostdlib --no-check-sections -T <splat .ld>`.
  - Overlays link against the rebuilt main EXE's symbols, so they follow it. This is what makes the build shiftable. Not with `ld --just-symbols=build/us/main.elf`: GNU ld 2.42 rejects every MIPS `jal` to a symbol taken that way (`R_MIPS_26 truncated to fit`, even 0x100 bytes away), while `%hi/%lo` and `.word` references resolve. `tools/ovl_symbols.py` exports the same symbols from main.elf as a linker script (`build/us/main.symbols.ld`, `-T`) and drops from splat's per-overlay undefined-symbol scripts every name main.elf defines, so main's symbol always wins. Resident symbols may move: `filter` matches them by name only and never compares splat's (original-layout) address with the rebuilt ELF's; it checks splat's address against the original layout instead (main's splat symbol files, or the address an auto name spells) and fails on a contradiction. What remains absolute in an overlay's link are addresses main never labels.
  - An overlay's output is the raw payload, `objcopy -O binary` (no PS-X header): `build/us/ovl/<id>.bin`, the exact bytes of its archive chunk. Splat's ROM-position bookkeeping (`__romPos`, aligned to 16 by default) is set to `align: 4` per segment so the sections stay contiguous in the file.
  - `objcopy -O binary`, then `tools/psxexe.py` writes the PS-X EXE header.
- **Packaging.** `tools/build_arc.py` rebuilds all 205 `CDDATA/DAT/*.BIN` archives into `build/us/disc/CDDATA/DAT/`
  (the layout the disc-image step reads). `configure.py` first unpacks each extracted archive with `mmlarc.py`'s
  splitter into `extract/us/arc/<NAME>/` (gitignored; re-run when the archive, the inventory or the tools change),
  leaving out the data file of every code chunk listed in `overlays.us.yaml`, so no extracted code can reach a
  rebuilt archive. One ninja edge per archive (`arc_pack`) reads its manifest and data files and the built
  `build/us/ovl/<id>.bin` of each code chunk it holds (all `archives:` entries: ST03 and ST03B both take
  `st03.bin`), so editing an overlay rebuilds exactly the archives that hold it. Archives without code go
  through the same edge. Pack fails, naming archive, chunk and sizes, if a payload's length differs from the chunk's,
  if the header's `size`/`sectors` do not describe it, or if the code chunks supplied are not exactly the inventory's.
  It does **not** resize: a different length moves every later chunk and file LBA, and the header `size` is the payload's
  unpadded length, which the sector-padded built file cannot tell. Recomputing `size`/`sectors` and the offsets
  belongs to the first shiftable build (with the disc-image step, which owns LBAs).
- **Disc image.** `tools/disc/patch_image.py` writes the files into a copy of `MML.bin` at their original LBAs and regenerates the per-sector error-correction data (EDC/ECC). Output: `build/us/MML.{bin,cue}` (`make disc`; not part of plain `make`, it copies ~0.5 GB). LBAs come from `extract/us/disc.xml` and sizes from the ISO9660 directory of the base image; a built file must keep its original size (larger is a gate D7 decision, smaller is refused because directory records are not rewritten). Every sector written is Mode 2 Form 1 in the base image, keeps its sync/header/subheader, and gets a new EDC/ECC (`tools/disc/cdsector.py`, from ECMA-130). mkpsxiso is used only if a file ever grows.
- **`make check`.** `sha1sum -c config/check.us.sha1` over the EXEs, payloads and archives, plus `tools/disc/verify.py --bin build/us/MML.bin` (the rebuilt image's full BIN and track 1 SHA-1 against `config/disc.us.yaml`).
- **Progress.**
  - objdiff targets come from splat's `--make-full-disasm-for-code`, assembled into `expected/` (`make expected`,
    `tools/expected.py`). It is a second splat run per unit, redirected to `expected/split/<unit>/` (its asm, linker
    script and symbol lists; `asm/` is not touched, no C file is read or created), so the target object is the
    original code of every function whether or not the C has replaced it. Each C segment's `.s` is assembled with the
    unit's own `as` flags into `expected/us/<unit path>/<file>.c.o`, the path of `build/us/…/<file>.c.o` with `build/`
    swapped for `expected/`. Asm-only segments (the SDK, crt0) have no C object and so no objdiff unit.
  - `configure.py` writes `objdiff.json` (gitignored, like `build.ninja`): one unit per C object (47: LOGO 1, main 2,
    44 overlays), `base_path` the built object, `target_path` the expected one, `metadata.source_path` the C file and
    one progress category: `main`, `logo`, `ovl-stage`, `ovl-shl`, `ovl-sup`. The SDK is excluded.
  - objdiff marks a function as not matched while the base object carries splat's `<func>.NON_MATCHING` symbol, which every
    `INCLUDE_ASM`'d function has (the `nonmatching` macro in the split `.s`). So an all-asm build reports 0% matched code
    (`make report`, `objdiff-cli report generate`), and a function counts once its C compiles without that symbol.
    With those symbols stripped from the base, every function of all 47 units is 100% identical to its target
    (`tests/test_expected.py`), which is what makes the targets trustworthy.
  - `tools/progress.py` (`make progress`) puts every game function in one tier, from the C source: `INCLUDE_ASM` = ASM,
    `#ifdef NON_MATCHING` C with the `INCLUDE_ASM` in its `#else` = FUNCTIONAL, plain C = MATCHING. The function set and
    sizes come from the expected objects' function symbols, so an original function that is neither in the C nor
    `INCLUDE_ASM`'d is an error. The C is not parsed for conditions: each file goes through the build's cpp (`configure.CPP`)
    with the unit's build flags (`configure.cpp_flags`), plain and with `-DNON_MATCHING`, and the output is scanned for
    top-level definitions in `.c` text (linemarkers; `.inc.c` bodies count); `INCLUDE_ASM` is recognised by the
    `# mml-include-asm NAME` assembler comment its expansion carries (`include/include_asm.h`). It reports functions and bytes per category, can cross-check its counts against an
    objdiff report (`--objdiff-report`), and `--write` (`make progress-record`) appends one dated row to
    `docs/progress.csv` (columns `<category>_{funcs,bytes}_{asm,functional,matching}` for `total` and each category;
    nothing is appended if the numbers equal the last row's). A MATCHING function is one the matching build compiles from C;
    whether it is byte-identical is `make check`'s job (and objdiff's).

### 2.3 Config and symbol conventions

- **Main/LOGO splat config:**
  - `platform: psx`, `compiler: GCC`
  - `section_order: [.rodata,.text,.data,.sdata,.sbss,.bss]`
  - `gp_value: 0x80097864` for main. LOGO uses its own crt0 value, `0x80059B14` (nothing in it is gp-relative).
  - `subalign: 4` for LOGO: there the default 16 shifts the code by 4 bytes, and 4 matches the original packing. Main and overlays start with 4 too, provisionally; verify it when each unit is built.
  - `migrate_rodata_to_functions: True` for LOGO and main (T2b): each function's `.s` carries the jump tables and strings only it references, so a `switch` function becomes C without a dangling table; what splat cannot give to one function is an `INCLUDE_RODATA` line in the C file (main has two, one in `game.c` and one in `stage_sounds.c`; LOGO none). The `.rodata` subsegments split the range by object (main: the 13 `game*.c` files, `game_envelope`, library `rodata`; LOGO: `main`, library `rodata`). The 44 overlays keep `False`: their jump tables live in `data` segments. `docs/rodata.md` has the mechanism, how gcc 2.7.2 orders `.rodata`, and the T8 split of `game.c` into 13 files (done; the text cuts are provisional).
  - `asm_jtbl_label_macro: jlabel`
  - `generate_asm_macros_files: False`: `include/macro.inc` and `include/gte_macros.inc` are copied once from splat's output and are versioned.
  - `find_file_boundaries: True` for the first split (main: its 12 candidate offsets became the T8 `.rodata` entries, `docs/rodata.md`)
- **Overlay configs** (`config/splat.us.ovl.<id>.yaml`, 44) are written by `tools/gen_ovl_yaml.py` and **committed**: a unit's yaml is where its split lives, so it is edited by hand once the unit is decompiled (more C files, named data). Each generated file starts with a `GENERATED` marker line; delete it to take a file over, after which the generator and `tests/test_gen_ovl_yaml.py` leave it alone (the tests keep every still-marked file equal to the generator's output, and check all 44 against `overlays.us.yaml`). Options: `global_vram_start: 0x80010000` / `global_vram_end: 0x80200000` (so main's addresses become symbols), `symbol_addrs_path: [symbols.us.main.psyq.txt, symbols.us.main.txt, symbols.us.ovl.<id>.txt]`, `subalign: 4` (checked: 16 shifts the code by 24 bytes in st00, 1 also matches), `migrate_rodata_to_functions: False` (True in the 28 overlays with jump tables in the head, whose text is several objects `text.c`, `text_<vram>.c`: `docs/rodata.md`, "Overlays"). Payloads are extracted by `tools/extract_ovl.py` into `extract/us/ovl/<id>.bin` (gitignored), which `configure.py` re-runs when an archive changes: the selected units' archives, `tools/extract_ovl.py` and `tools/mmlarc.py` are inputs of the `build.ninja` regeneration edge, so plain `ninja` notices too, and a cached payload is reused only if its size and SHA-1 match the inventory and it is not older than its archive.
- **Overlay layout.** Every payload is three top-level splat segments, one linker section each, because the file order is data, code, data and splat orders sections within a segment: `head` (data: id word and tables), `text` (`c`, from the entry address to just past the last `jr $ra`), `data` (jump tables, script data, zero padding to the file size).
- **Symbols.**
  - One sorted file per link unit.
  - Format: `name = 0x8XXXXXXX; // type:func size:0x..`.
  - Names: TCRF-attested Capcom names when the match is certain; otherwise Capcom style (`Subsys_verb_noun`); defaults are `func_`/`D_`/`jtbl_`.
- **Structs** go in `include/game/*.h`, with `STATIC_ASSERT(sizeof(PL_WORK)==0x5F4)` and offset checks. These also protect the PC build's struct layouts.

### 2.4 Overlay model

- **Link units.** One link unit per unique payload (44). Archives that share a payload (e.g. `ST03B`) are listed in `used_by` in `overlays.us.yaml`.
- **Entry conventions:**
  - stage overlays start with a `u32` (a per-stage id: 0x13 for st00, one more for each unit after) followed by tables of code pointers and parameters at 0x80100000; the code starts at the entry address the resident table at 0x80089714 in ROCK_NEO.EXE holds for the stage (index = the unit's hex number), which is not always the lowest table pointer. st18 (`entry_table: unknown` in the inventory) has no table: its code starts at 0x80100004, like an SHL unit;
  - SUPPORT starts with a pointer table at 0x801D8000, code from 0x801D8130;
  - SHL starts with a `u32 id`, with code from 0x800D8804.
- **Duplicates.** A function repeated across overlays is written once in `src/ovl/common/*.inc.c` and `#include`d by each copy.
- **Non-code chunks** (models, maps, textures, sound) are extracted assets. They are repacked unchanged and their formats documented as needed. They are not decompiled.

### 2.5 Function status tiers

```c
INCLUDE_ASM("asm/us/main/nonmatchings/cd", func_8002A1B4);           // ASM
#ifdef NON_MATCHING   // FUNCTIONAL: <reason>; equiv: tests/equiv/func_80104C20.yaml
void func_80104C20(EM_WORK* em) { ... }
#else
INCLUDE_ASM("asm/us/ovl/st05/nonmatchings/em", func_80104C20);
#endif
// MATCHING: plain C
```

`tools/progress.py` classifies every function by tier and appends a row to `docs/progress.csv`.

### 2.6 How the AI agent works on the project

**`CLAUDE.md`** (under about 300 lines, linking to `docs/`) covers:
- **Golden rules:**
  - `make check` must be green at each commit's revision before it merges (documents-only commits exempt: `CLAUDE.md`, golden rule 3);
  - never stage game bytes or asm;
  - never push;
  - no leaked material;
  - stop at decision gates.
- **Reference:** command cheat sheet, directory map, compiler presets and `-G` rules, key addresses.
- **Portability rules:**
  - GTE only through `include/gte.h`. The inline asm is guarded by `!VERSION_PC && !PERMUTER && !M2CTX`.
  - Scratchpad only through `SCRATCHPAD(off)`.
  - Fixed addresses only through `include/memmap.h`.
  - Ordering tables and primitives only through the classic libgpu macros.
  - `VERSION_PC` code only in `src/pc/` or at `PC_HOOK()` sites.
  - From M6 (planned): the C1–C8 conventions of §2.7 (`PS1_P`/`PS1_A` for addresses stored in disc/EXE data, `PS1_LAYOUT`,
    no literal PS1 addresses outside `include/memmap.h`, libgpu macros only), checked by `make pc-check`.
- **Troubleshooting for gp and rodata problems.**

**Per-function loop:**
```
.venv/bin/python tools/next.py --segment main -n 5 [--explain] # score: roadmap priority, duplicate count, callees
                                                               # already in C, callers, size, finishing a TU
.venv/bin/python tools/decompile.py func_X --write             # m2ctx + m2c → replaces INCLUDE_ASM
ninja && .venv/bin/python tools/diff.py func_X                 # iterate to zero diff
tools/permute.sh func_X --time 30m --cores 8 --detach           # MJS client; preparation/search collection: docs/mjs.md, One-function permuter
make check && git commit -m "[main] match func_X -> Cd_read_comb"
```
- **Rodata layout is invisible to `tools/diff.py`.** It compares single functions in unlinked objects, so `.rodata` size/address drift (a jump table or string off by 4 or 8 bytes, see `docs/rodata.md`) can leave every function at `MATCH` while the linked EXE is wrong. `make check` catches it, so it must pass after any function that carries rodata (jump table, string, const data) becomes C, before the commit.
- **`.venv/bin/python tools/diff.py func_X`.**
  - Finds the unit from the name (`--unit` if several have it) and diffs that one function with asm-differ, built object against expected object.
  - Relocations are compared by symbol, so a wrong symbol differs and an address-only change does not.
  - Prints the differing lines with context and ends with `diff: func_X (main/game): MATCH` or `N differing lines`. Trailing `nop`s inside the function count, and a different function symbol size is a difference. Exit 0 match, 1 difference, 2 error, including a built object that `ninja -n` says is out of date (edited C file, header, `.inc` or `.s`: run `ninja`, or pass `-m`) or an expected object that is (`make expected`).
- **`.venv/bin/python tools/next.py [--segment main|logo|ovl-stage|ovl-shl|ovl-sup|<unit>] [-n N] [--explain] [--json] [--all]`.**
  - Lists the N best functions that are still `INCLUDE_ASM` (tier ASM of `tools/progress.py`) in a segment: a progress category, one unit (`main/game`, `st05/title_intro_raid_scenes`) or a link unit (`st05`). Default `main`, 10.
  - **Blocked functions are left out** (`--all` lists them, last, marked with the reason). It is read from the function's own splat `.s` (`docs/rodata.md`): a jump table at 4 mod 8 of the unit's `.rodata`, or a string or const data in a `-G` unit behind an `INCLUDE_RODATA` blob of the same C file (cc1 emits it ahead of the blob), cannot match in a file that holds another parity or a lower blob (the T8 split, done, gave each jump-table parity its own file; a string behind a blob of its own file waits until the blob is C too). Overlay functions that use a jump table of the data `.s` are only penalised.
  - **Hard functions are left out too**: a `### func_X (`src/<unit>.c`, ...)` heading in `docs/hard.md` or a split `docs/hard-*.md` (the log of functions that spent their time box) removes that function from the ranking; `--all` lists it marked `HARD`. Only headings outside code fences count, and the C file in the heading scopes it to one unit.
  - **Score** = sum of `weight * factor`, every factor 0..1, weights in one dict at the top of the script: size (instructions, smaller first), leaf, fraction of its game callees already C (own unit, and main for an overlay), callers among the still-ASM functions of the segment, other copies from `tools/dupes.py` (mapped to the function by start address, cached in `build/us/next/dupes.json`, off with a note if the disc is not extracted), the tier from `config/roadmap.us.yaml` (format in the file; no rule = neutral), and finishing a TU (1 / functions still ASM in its file).
  - `--explain` prints every factor as `value*weight`; `--json` is the same data for scripts. The main segment takes about a second once dupes is cached.
- **`.venv/bin/python tools/m2ctx.py` and `.venv/bin/python tools/decompile.py func_X [--write]`.**
  - `m2ctx.py` runs the build's cpp (`configure.CPP`) on the unit's C file with the unit's own flags (`configure.cpp_flags`, the same source `tools/progress.py` uses) plus `-DM2CTX`, and cleans the result for m2c's parser: no linemarkers or `#` lines, every function definition reduced to its prototype, no stray `;`. It writes `build/us/ctx/<unit>.ctx.c`. `INCLUDE_ASM` is empty under `M2CTX` (`include/include_asm.h`).
  - `decompile.py` finds the unit as `diff.py` does, reads the `INCLUDE_ASM("<folder>", func_X);` line for the function's `.s` and the unit's data directory, and runs m2c (`--target mipsel-gcc-c --context <ctx>`) on that `.s` plus every other `.s` that defines a rodata symbol (`jtbl_*`, `D_*`) the function uses but does not define itself: the `INCLUDE_RODATA` files next to it, the unit's `*.rodata.s`, and for a `jtbl_*` any data `.s` (overlays keep their tables in `data`). In LOGO and main the tables and single-use strings are already in the function's own `.s`. `%gp_rel(sym)($gp)` needs no extra input.
  - `--write` replaces that one line with m2c's C and the externs m2c reports, turned into C the compiler takes (unknown return type `void`, unknown parameter types `()`, unknown data type `s32`) and not repeated if the file has them. In a unit with a small-data limit (main) it comments the data symbols the asm reaches through `%hi/%lo` instead of `$gp`: a scalar `extern` is addressed through `$gp` (our maspsx patch), so those must be declared larger than `-G` or unsized. It refuses when the line is not there (already C), is there twice, or is inside `#ifdef NON_MATCHING`, and warns about `M2C_*` macros, `?` types and jump tables.
  - The output is raw m2c: `void *arg0` with `arg0->unk4` needs a struct before it compiles. A `switch` function in LOGO or main links (its table leaves with it), but only matches if its table has the right address in its `game*.c` file (`docs/rodata.md`: the T8 split put each table parity in its own file; a C string behind a blob of its file does not match); in an overlay the table stays in the data `.s` and its dangling `.L` labels break the link until it is removed by hand (`--write` warns).
- **Time box:** 45 minutes of manual work plus 30 minutes of permuter time.
- **If it still doesn't match:**
  - needed now for the PC build: make it FUNCTIONAL and add an equivalence test;
  - otherwise leave it as ASM and log the best score in `docs/hard.md`.
- **Commits.**
  - One function per commit, or up to 5 trivial ones from the same unit.
  - Prefixes: `[main]`, `[st05]`, `[sym]`, `[tools]`.
  - Renames and struct work go in their own commits.
- **Sessions.**
  - Start with `/pickup` (reads `HANDOFF.md`), then `make check`.
  - Claim a unit in `docs/claims.md`. Parallel sessions use one git worktree per overlay.
  - End by updating `HANDOFF.md`: done, state, next 3 actions, questions.
- **Your role:**
  - `sudo` installs;
  - decisions at the gates;
  - checklist play-tests;
  - one play session for stage mapping;
  - an occasional `/code-review`.

### 2.7 PC port architecture

**Why x86-64 with real pointers** (user decision, 2026-10-01). The PC build is an ordinary 64-bit program. The game's *own*
structures hold real `T *` pointers; the data it reads from the disc and the EXE keeps its PS1 layout (4-byte addresses)
because the same C code walks both builds. This needs no 32-bit libraries and no fixed addresses. PS1 save compatibility is
not needed. Names below that are not in the tree today (`PS1_LAYOUT`, `NATIVE_ONLY`, `BUF_PTR()`, `tools/pc/closure.py`) are planned for M6/M7;
the tree has `include/version.h`'s `VERSION_US`/`VERSION_PC` check, `include/memmap.h` (PC side: `MEMMAP_PTR` translates; the RAM/scratchpad constants), `include/ps1ptr.h` (`PS1_P`/`PS1_A`, `PRIM_BUF`, `g_arena`), `include/psyq/libc.h`, `config/pc_native_data.yaml` (empty), `make pc-check` (`tools/pc/pc_check.py`, `config/pc_lint_acknowledged.yaml`), and the PC build skeleton (M6 task 2, `make pc` / `make pc-test`: `tools/pc/configure_pc.py`, `gen_syms.py`, `build_sdl3.py`, `src/pc/runtime/` with `ps1ram`, `g_scratch`, `ps1_to_host`/`ps1_from_host` and the arena script, `src/pc/selftest/`), and the ordering-table layer (M6 task 3: the link macros and `P_TAG` in `include/psyq/libgpu.h` on both platforms, `src/pc/psyq/libgpu.c` with `ClearOTag`/`ClearOTagR`/`DrawOTag`, `src/pc/gpu/gpu_classic.c` the walker with its sink, `src/pc/gputest/`; `gpu_soft.{c,h}`, the software GPU, exists since M6 task 5 round 1 (untextured core) and round 2 (textured drawing; `src/pc/gpusoft/` tests it, `pc_gpusoft`); round 2 also added the classic primitive types and `set*`/`get*` macros to `include/psyq/libgpu.h` (`POLY_*`, `LINE_*`, `SPRT*`, `TILE*`, `DR_*`, `RECT`, `DRAWENV`, `DISPENV`; `setPolyFT4`, `setXY4`, `setUV4`, `getTPage`, `getClut`, …) and the libgpu HLE in `src/pc/psyq/libgpu.c` (`GetTPage`, `GetClut`, `SetSemiTrans`, `SetTile`, `SetDrawMove`, `SetDrawMode`, `SetDrawArea`, `LoadImage`, `StoreImage`, `MoveImage`, `ClearImage`, `DrawSync`, `PutDrawEnv`, `PutDispEnv`, `SetDefDrawEnv`, `SetDefDispEnv`, `ResetGraph`, `SetDispMask`; the choices are tabled in `docs/pc-port/libgpu-hle.md`, "libgpu HLE", for round 3's Redux comparison)), and the matching-safety corpus (M6 task 4: `tests/test_ps1_macro_identity.py`, cc1 identity of `PS1_P`/`PS1_A` and the link macros against hand-written forms; `docs/pc-port/matching-safety.md`, "Matching safety"); how to build and the exact rules are in `docs/pc-port.md`.

1. **Compile flags:** the same `src/**` built with `-m64 -DVERSION_PC -DNON_MATCHING -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie -no-pie -fdata-sections -ffunction-sections` (`VERSION_US` is *not* defined together with `VERSION_PC`; `include/version.h` rejects both). The `sizeof(void *) == 4` assert in `include/common.h` becomes PS1-only. `make pc-check` compiles every PC-built file with `-Wint-to-pointer-cast -Wpointer-to-int-cast -Werror` and a portability lint (M6 task 1, done: the trial of the 132 MATCHING main functions gave 1 error and 2 warnings, plus a hand-declared `memcpy` that host gcc rejects, now `include/psyq/libc.h`; all fixed, `-DM2CTX` drops `INCLUDE_ASM`). The real PC build (`make pc`) needs no `-DM2CTX`: `include/include_asm.h` makes `INCLUDE_ASM`/`INCLUDE_RODATA` empty under `VERSION_PC` as well, and it compiles with `-fcommon` (the PS1 compilers' tentative-definition model) on top of the flags listed.
2. **Memory.**
   - **`ps1ram`** is a 2 MiB NOBITS array at an address chosen by the linker (`src/pc/runtime/ps1ram.c`; not a fixed address: a fixed 0x80000000 mapping fails under ASan). It holds the PS1 RAM image: the main EXE's data copied from your disc as the BIOS does, and disc chunks copied verbatim at `load_address & 0x1FFFFF`. `g_scratch` is the scratchpad (at least 0x2000 bytes for the literal offsets the game uses).
   - **Not-yet-decompiled data symbols** (`D_xxxxxxxx`) are linker symbols placed in `ps1ram` (`PROVIDE(D_800C3560 = ps1ram + 0xC3560);` lines in a generated linker input file rather than thousands of `--defsym` flags; `tools/pc/gen_syms.py` writes `build/pc/syms.ld`, from the matching build's ELF symbol table; addresses and names only, never committed); a symbol defined in C is dropped from the list. PS1 layout is therefore kept for everything not yet converted.
   - **Translation (D10, decided).** `PS1_P(T, v)` turns a stored 4-byte PS1 address into a host pointer (`ps1ram + (v & 0x1FFFFF)`, with a second base for the scratchpad, range-asserted); `PS1_A(p)` is the reverse for objects inside `ps1ram`. On the PS1 they are the plain casts. Converting a format to native pointers at load is a later per-format option only.
   - **Conventions (C1–C8).** C1: an address read verbatim from disc/EXE is a `u32` field followed with `PS1_P`. C2: a struct the game creates may hold `T *`. C3: `PS1_LAYOUT(Type, size)` for types backed by `ps1ram` (a structure read verbatim from disc/EXE, or the target of an address stored in disc data, is one), `NATIVE_ONLY(Type)` for natively defined types. C4: libc through `include/psyq/libc.h`. C5: no literal PS1 address in `src/**` outside `include/memmap.h`. C6: ordering tables/primitives only through the libgpu macros. C7: no byte-offset arithmetic across record boundaries in new C (type the record, or tag it `/* PS1-layout */`). C8: an `extern` whose type contains a pointer needs a native definition (`config/pc_native_data.yaml`). On the PS1 each expands to what the code says today; `make check` stays the proof, `make pc-check` proves the PC side compiles.
   - **Ordering tables.** The 24-bit tag keeps its size and holds a byte offset into one arena (`ps1ram` followed by the `.psxprim` section for natively defined primitive buffers, at most 16 MiB). Primitive structs and byte-sized buffers keep their PS1 sizes. Task 7 (`docs/pc-ordering.md`, "Game ordering tables and primitive buffers") mapped the game's own buffers: all of them (display states, the 4096-entry big OT, the 512-entry OTs, the two 128 KiB primitive buffers at `0x801B8000`/`0x801D8000`, about 28 KB used in the measured first-stage run, capacities inferred) sit at fixed addresses in `ps1ram`, so `.psxprim` stays empty for now (its `0x4A120`-byte subtotal is not an exhaustive migration inventory); `0x801F2000` is a chunk load address and `0x8015BC00` a flag bitmap, neither an OT or primitive buffer.
3. **Function identity.** None: the PC binary contains only C. A function that is still `INCLUDE_ASM` and reachable from the PC entry is generated as a stub that names itself and aborts (`pc_missing_func`); `tools/pc/closure.py` lists those stubs by priority for `tools/next.py` and emits the R4 table (`pc_ps1_fn`: PS1 code address → function; `pc_ps1_fn_addr`: the reverse, for code addresses stored into `ps1ram`). The stub list is exactly the symbols `libgame.a` does not define, as weak definitions linked last. Kernel threads are coroutines (`pc_coro`, ucontext; D-M7) behind `src/pc/psyq/libkernel.c`.
4. **No interpreter.** The oracles are PCSX-Redux (golden traces, RAM/VRAM hashes, test vectors) and the PS1 build; FUNCTIONAL equivalence tests run native C on a PS1-layout RAM snapshot loaded into `ps1ram` (a generated converter for structures that hold native pointers).
5. **Platform layer (our own code; no third-party SDK port).** The boundary is the Psy-Q API (**decided 2026-10-01**, D8): `src/pc/psyq/` implements natively the library functions the game calls (`docs/psyq.md`, "Every library function called from game code"), written from public hardware documentation (psx-spx) and from behaviour observed in PCSX-Redux used as a black box; no BIOS, no emulated hardware registers, a virtual vsync clock drives callbacks; each function is verified by trace-and-compare against Redux running the original library. Library code stays `INCLUDE_ASM` and never enters the PC binary. Game code includes only our `include/psyq/libgpu.h` (classic primitive layout); `src/pc/gpu/gpu_classic.c` walks the arena-offset links and feeds `src/pc/gpu/gpu_soft.c`, a software rasterizer into a 1024×512×16 VRAM presented through an SDL3 texture (**decided 2026-10-01**, D3; a GL/SDL_GPU backend later behind the same interface; the fidelity bar is regression against PCSX-Redux, not hardware-exact). Also `src/pc/gte/` (from psx-spx, tested against Redux vectors), `src/pc/cd/` (CUE/BIN reader, command state machine, XA-ADPCM decoder → SDL3 audio stream), `src/pc/runtime/pad.c` (SDL3 gamepad/keyboard → BIOS pad buffer), `clock.c`. SDL3 (zlib) is the only third-party runtime dependency, built 64-bit static from the pinned tarball. Sound is needed only after the title boots: until then libsnd/libspu are API-boundary stubs with no audio (D-M7, two recorded contracts); D9 is native HLE of libsnd/libspu.
6. **Overlays (decided, D-M7).** All 44 are linked into the one binary (`ld -r` per overlay, then `objcopy --redefine-syms` prefixes every symbol the overlay defines as `<id>__NAME`, since 2,947 names are defined in more than one overlay at the same window address; a generated `ovl_<id>_fns[]` table of function pointers keeps the original addresses, selected by the id the chunk loader records for the loaded window); st01 is built first, the others as the decomp lane delivers them. No code is loaded into the 0x80100000 / 0x800D8800 windows, but chunk bytes, code included, are copied verbatim into `ps1ram` at the header address (the image stays Redux-comparable and disc pointers into a window stay valid); overlay data lives there too.
7. **Boot and assets.** LOGO is skipped; the runtime does crt0's job. All assets come from your disc image at runtime (CUE/BIN now, CHD later via libchdr).
8. **Windows (later):** MinGW-w64 x86_64 (D5 spike). No fixed-address placement is needed unless the optional fixed-window fast path of M10 is adopted.

**Fallback if the M6 data-model test fails:** if translating at access proves too error-prone for a given format, convert that format to native pointers at load (per-format relocation) behind the same `include/formats/*.h` accessors; the rest of the design is unaffected.

---

## Part 3: Incremental execution

A "session" is about 2–4 supervised agent hours; the calendar figures assume about 5 sessions a week.

| M | Deliverables | Exit criteria | Sessions | Needs |
|---|---|---|---|---|
| **M0 Bootstrap** | • Skeleton, `.gitignore`, hooks, `Makefile`/`configure.py` stubs<br>• `requirements.txt`, `fetch.py` + lock<br>• Disc extracted and verified<br>• `CLAUDE.md` v1, `README`, `docs/PLAN.md` (this plan), `docs/legal.md`, `HANDOFF.md` | • `make setup tools extract` + `verify.py` pass from a fresh clone<br>• The hook rejects a staged dummy `.bin` | 1–2 | — |
| **M1 Recon** | • `exeinfo`, `psyq_detect`/`psyq_sigs`<br>• `mmlarc` round-trip<br>• `overlays.us.yaml`<br>• `memory-map.md`, draft `boot-flow.md`, `psyq.md` | • **205/205** archives round-trip<br>• 44 units correctly deduplicated<br>• Every byte of library `.text` classified with evidence (library / different build / game code), named where the evidence allows (US: ROCK_NEO 84.8%, LOGO 90.6% function-named)<br>• libgs/libpress usage known | 3–6 | M0 |
| **M2 Compiler pin** | • `compiler_matrix.py` + corpus<br>• `docs/compiler.md`, `compilers.yaml` | At least 90% of the corpus matches exactly | 2–4 | M0 (parallel with M1) |
| **M3 Matching skeleton** | • All splat configs, full `configure.py`<br>• `psxexe.py`, `pack`, `patch_image.py`<br>• `check.us.sha1`, objdiff, `progress.py` v0 | • Clean clone → `make && make check` is **green** for 2 EXEs, 44 payloads, 205 archives and track 1<br>• Build takes under 2 minutes | 5–10 | M1, M2 |
| **M4 Foundation C** | • Headers<br>• `m2ctx`/`decompile`/`diff`/`permute`/`next.py`, `dupes.py`<br>• First units: LOGO game code, main loop and task system, file table/CD reader, chunk loader/overlay dispatch, memory utilities, fixed-point math, pad | • At least 100 main functions MATCHING across at least 8 units, **including the loader**<br>• Workflow proven<br>• **Closed 2026-09-30** (see below) | 6–12 | M3 |
| **M5 Shiftable + NON_MATCHING PS1 builds** | • Symbolic references everywhere<br>• `make shift` (inserts padding)<br>• `make nonmatching`<br>• `redux/boot_smoke.lua` | Shifted and non-matching images boot to the title and the first stage in PCSX-Redux<br>• **Closed 2026-10-01** (see below) | 2–4 | M3 (can slip past M7) |
| **M6 PC runtime spike** (gates D3/D8/D10) | • SDL3 (64-bit, static)<br>• `ps1ram` + `--defsym` data symbols, `ps1ptr.h`, `PS1_LAYOUT`<br>• PC libgpu macro layer + `gpu_classic` + software GP0/GP1 rasterizer, GTE, CD/XA, pad (HLE at the Psy-Q API)<br>• `make pc-check`, ASan/UBSan test builds, Redux vectors and traces | A test program:<br>• renders a TIM-textured polygon from an ordering table built with the PC libgpu macros (VRAM equals Redux)<br>• gets GTE results equal to PCSX-Redux<br>• reads ROCK_NEO by LBA, SHA-1 correct, into `ps1ram`<br>• plays an XA file<br>• reads the pad<br>• walks one stage archive's chunks through `PS1_P` and matches a Python reference<br>• `make pc-check` and ASan/UBSan clean<br>• **Exit tests pass 2026-10-02; closed 2026-10-18** (the user's two checks done 2026-10-17, `tools/ci_local.sh --pc` PASS on `46d7d492`; see below) | 7–11 | M3, M1 |
| **M7 PC link bring-up** (mechanisms decided at D-M7) | • PC entry, task loop, loader and chunk loader as C<br>• `pc_coro` (ucontext, 5-function API) and `src/pc/psyq/libkernel.c` (`OpenTh`/`ChangeTh`/`CloseTh`, critical sections, the event calls), with a kernel block in `ps1ram`<br>• `tools/pc/closure.py` + `pc_missing_func` stubs for the asm functions the closure reaches, and the R4 table (`pc_ps1_fn`/`pc_ps1_fn_addr`)<br>• Overlays linked into the one binary with prefixed symbols (`<id>__NAME`, `objcopy --redefine-syms`), st01 first<br>• libgte/libsys set-up HLE; libsnd/libspu API-boundary stubs, no audio (two recorded contracts)<br>• `tools/pc/redux_ramhash.py` + `config/pc_ram_excluded.yaml`: the Redux RAM page comparison at the boot rung<br>• Memory-card HLE and saves (our own format), last, after the title | A PC binary that links on every commit and climbs the bring-up ladder below as far as the C closure reaches; the first rung is a Redux-comparable RAM image after the first disc read (the **boot rung**, D4′); the first milestone is the title screen + New Game menu. Phases: infrastructure in parallel with the FUNCTIONAL-first decomp lane, then the boot rung, then the title and menu. | 4–8 (+3–6 for sound, after the title boots) | M6, M3, M1 |
| **M8 Main EXE → 100% C** | Subsystems in the order below; PC frame rungs advance with them | • 100% C, at least 97% MATCHING<br>• All FUNCTIONAL functions tested<br>• The PC build runs the title, menu and first stage frames | 40–80 | M4 |
| **M9 Overlays → 100% C** | Order below | Per overlay: SHA-1 green, 100% C, play-test passes on PC | 150–300 | M3 (easier after M8) |
| **M10 Native polish** | • CHD input<br>• Build-from-your-own-disc documentation<br>• Optional fixed-window fast path (`ps1ram` at a fixed address; not usable under ASan) | Full playthrough on Linux | 8–15 | M8, M9 |
| **M11 Windows** | MinGW-w64 x86_64, D5 spike | Runs on Windows 10/11 x64 | 4–8 | M10 |
| **Release 1.0** | The base game as shipped, with no gameplay or menu changes: the PC port of M10 + M11 | M10 and M11 exit criteria met | — | M10, M11 |
| **Release 2.0** (user decisions 2026-12-01) | 1.0 plus optional features, on `mml1-2.0`; feature list and design notes in `docs/design-2.0/` on that branch; no 2.0 code before the 1.0 tag | Features are options; PS1 bytes never change (the "every feature off replays 1.0" check was dropped: user 2026-12-20, FOUND-Q4) | — | Release 1.0 |

**After 1.0, do not forget (user decisions 2026-11-10 and 2026-12-01): record types per object kind.** Different object kinds use the same bytes of the shared stage record (`StgRec`) differently, so about 400 word accesses and the pair / four-field / computed-pair macro sites (`tools/devicelint.py --classify`; studies `docs/hard/hard-m7-d16study1.md`, `docs/hard/hard-m7-d16study2.md`) stand in for real types. This work is part of Release 2.0 and starts after the 1.0 tag: give each object kind its own record type, kind by kind as each is understood, and replace the macros and casts with plain field accesses. It changes no PS1 bytes and lands on `mml1-2.0`: a census first, then a record is typed only where a 2.0 feature needs it, each batch on the user's go (user 2026-12-20, FOUND-Q7). Not before the tag: weeks of struct work with a risk to matching and no gain for the 1.0 port.

**Releases (user decision 2026-11-07):** release 1.0 is the base game with no changes (no Options menu or other additions). New features, the Options menu first, come in Release 2.0 (user decisions 2026-12-01); its feature list and design notes live in `docs/design-2.0/` on `mml1-2.0`.

The branch layout after the cutover (user decisions 2026-12-01):

| Branch | Holds |
|---|---|
| `master` | Documentation only: project, releases, branch table, licence and legal note; fresh history sharing no commits with the code branches. |
| `mml1-1.0` | Today's master with its full history: the matching decompilation and pure 1.0 port. Frozen since 1.0.1 (2026-12-21): only outside pull requests go in, then merged into 2.0 on demand (user 2026-12-20, FOUND-Q3). |
| `mml1-2.0` | The integration branch since 2026-12-21 and the one 2.0 branch, 1.0 plus optional features (byte-neutral source work too); Linux/Windows differences are build switches. |

Merges go one way, `mml1-1.0` -> `mml1-2.0`, with no game-behaviour changes flowing back. The cutover is right after the 1.0 tag; until then work stays on `master` (user decisions 2026-12-01). Before any branch is renamed, replaced, deleted or pushed, every lane must be committed and clean and a whole-repository backup must be checked, with one copy here and a second on chris-compiler. Show the user the backup locations, checksums, checked commit IDs and proposed steps first. Replacing the published `master` is the user's own step (golden rule 2); this records the layout, not the cutover.

**M4 closed 2026-09-30** (user decision): 132 main functions MATCHING across 13 main units (plus 31 in LOGO); the loader
(0x8001B3E4–0x8001D7E4) is MATCHING except five functions logged in `docs/hard.md`. Four of them
(`Cd_state_read_range`, `func_8001C95C`, `Cd_read_buffer_start`, `Cd_ring_read_start`) match or come close only with
`-fno-expensive-optimizations`, which the file does not get (`docs/compiler.md`,
"-fno-expensive-optimizations, observed and not adopted"); the fifth, the chunk dispatcher `Cd_state_read_chunks`,
is at 88 differing lines after two attempts. They stay `INCLUDE_ASM` as ordinary hard-list items, not M4
blockers. Revisit them if functions in other files also match only with that flag (evidence about the
original build), or if a per-function compiler-option mechanism is ever adopted.

**M5 decisions (2026-10-01)** (user decisions, each the recommended option of the M5 study):
- **D7:** `ROCK_NEO.EXE` keeps its 825,344 bytes. A shifted build pays for its padding with the zero fill after `.bss`
  (budget 0x13178 bytes), and the disc is still patched in place. A full mkpsxiso rebuild is needed only if a build ever
  exceeds the budget.
- **Absolute references:** a post-link fixup tool plus a committed census and acknowledgement list; a new unrelocated
  main-range literal fails `make check`. Symbolize gradually, as functions become C; no hand symbolization now.
- **Scope:** `make shift` shifts main only. Overlays are relinked against the shifted main but not shifted; shifting
  them is an optional later pass.
- **Smoke:** title, then the New Game menu, then the first stage, then alive for 300–600 frames with no CPU exception and
  a non-blank frame, on the interpreter (not the dynarec). Screenshots are never committed (`build/` only).

The census and its tripwire exist: `tools/absrefs.py` counts the references that do not follow a shift, the committed
`config/shift_acknowledged.us.yaml` lists them (counts per unit, object and category), and `make check` fails when one
grows or a new one appears (`docs/shift.md`). That tripwire is what keeps main shiftable as functions become C. `make shift` and
`make nonmatching` exist; `make shift-check` and `make nonmatching-check` (build, count assertion, disc, boot smoke) are the M5
exit checks, not part of `make check` (the smoke takes about a minute each). The mechanism, the census tables and how to read a
failure are in `docs/shift.md`.

**M5 closed 2026-10-01** (user decision). The exit checks passed on `dc4cdfa`: `make shift-check` (seed 1, object mode: pads in
49 of 70 objects, 0x2e90 bytes in total; fixups 810 word + 9 lui + 1 jump in 45 payloads, equal to the census) and
`make nonmatching-check`, each booting to the title, the New Game menu and the first stage and staying alive 450 frames;
`make check` is green with 5,829 main-range reference sites acknowledged.
- `make nonmatching` is proven only as plumbing: no FUNCTIONAL function exists yet, so its image is the matching build's
  bytes. It gets real coverage when the first FUNCTIONAL function lands.
- "Symbolic references everywhere" is met by the census, the tripwire and the fixups, not by symbolizing: references are
  symbolized gradually as functions become C (M5 decisions above).
- Deferred (user decision): shifting LOGO and the overlays stays an optional later pass; only main is shifted.
- Rule 7: `tools/ci_local.sh` was written for this close (M4 closed without it) and passed on `b0df782` (clean worktree:
  setup, tools, extract, build, check, hygiene, clean tree; 93 s).

**M6 decisions (2026-10-01)** (user decisions, from the M6 studies):
- **psyz: not used at all** (not as a submodule, partially, or as reading material), chosen over a pinned opt-in submodule
  because psyz's PC library compiles its own decompilation of Sony's Psy-Q SDK libraries and "Unlicensed" API headers
  (`docs/legal.md`). The platform layer is our own code, written from public hardware documentation and Redux black-box behaviour.
- **PC port is x86-64 with real pointers** (replaces the i686 plan of the first M6 round). No i386/multiarch packages: the
  user's NVIDIA 64-bit stack must stay untouched (the i386 route was offered, with 0 removals simulated, and declined).
  PS1 save compatibility is not needed.
- **D2 (superseded):** the linker-placed NOBITS segments (`.psxram` 0x80000000, `.psxsp` 0x1F800000) and their start-up
  self-check are gone; D10 replaces D2.
- **D10 (decided):** translate at access. Disc/EXE data keeps PS1 layout in a host-allocated 2 MiB `ps1ram` (no fixed
  address: a fixed 0x80000000 mapping fails under ASan); stored addresses are followed with `PS1_P()`/`PS1_A()` (plain
  casts on the PS1); game-created structs hold real pointers. Per-format conversion at load stays a later per-format option.
- **D3:** own `gpu_classic.c` plus own software GP0/GP1 rasterizer (1024×512×16 VRAM, presented via an SDL3 texture);
  a GL/SDL_GPU backend later behind the same interface. Fidelity bar: regression vs PCSX-Redux, not hardware-exact.
- **D8 (new):** HLE at the Psy-Q API (`src/pc/psyq/`), verified by Redux trace-and-compare; library code stays
  `INCLUDE_ASM` and never enters the PC binary. Register-level LLE rejected (it needs our own BIOS and is throwaway at M10).
- **Hybrid dropped:** the PC build contains only C (no interpreter, bridge, `abi_exceptions` or function-identity stubs),
  and what is retired is testing the hybrid interpreter against Unicorn. Standalone FUNCTIONAL equivalence tests stay (§5
  of Verification: the original code run in Redux, or optionally Unicorn, against the native C on a PS1-layout `ps1ram`
  snapshot). In its place: a link-closure tool (`tools/pc/closure.py`) and `pc_missing_func` stubs, so the
  next function to decompile is the one that blocks the next PC frame. **D4 retired**; **D4′** is a checkpoint at the end of
  M6 (confirm the data model and the exit tests; choose the first PC milestone).
- **D9 (decided 2026-11-05, option C of `docs/sound-d9-study.md`):** native libsnd HLE above a software SPU, with libspu HLE feeding the same voices (one sample memory, 24 voices, one timeline); budget 12–20 developer days. First milestone: the game-over jingle plays and ends without a Start press, its calls, voice events and end frame compared with PCSX-Redux; a dry first render is labeled "no reverb". Taken as the study's defaults, not asked: fidelity bar first = timing and voice decisions plus a convincing listening check (a measured PCM tolerance incl. interpolation/reverb comes later, before D9 is called complete); timed voice/return traces plus listening first, no new capture-tooling evaluation yet; keep the runtime's exact-60-Hz clock (a console-rate clock is a separate decision).
- **GPU:** software first on 64-bit; the NVIDIA 64-bit stack is available for a later GL/SDL_GPU backend.
- **Defaults:** SDL3 release-3.4.16 via a `tools/fetch.py` tarball + sha256 (the `sdl3-src` lock entry; CMake is used only to build SDL3 itself), built 64-bit from the installed amd64 packages (no apt step); own ninja generator `tools/pc/configure_pc.py`;
  `make pc*` is never part of `make`, `make check` or `tools/ci_local.sh`; XA checked against our own Python reference
  decoder plus one human listen.
- **Sizes:** M6 7–11 sessions, M7 4–8 (+3–6 for sound, after the title boots).

**M6 exit tests pass (2026-10-02, `429e228`); M6 closes at gate D4′** (the user's decision), after two checks only the user can make:
listening to a decoded XA stream (`build/pc/pc_xaplay --listen ...`) and a real keyboard or controller
(`build/pc/pc_padinput --interactive`); the command lines are in `docs/pc-port/m6-exit-review.md`, "M6 exit review". All eight exit tests of the M6 design
(GPU scene and VRAM against Redux, GTE vectors, `ROCK_NEO.EXE` by LBA, XA against the Python reference, pad, the data-model walk, `make pc-check` with
`make check`, ASan/UBSan) pass, as do `make smoke` and `tools/ci_local.sh --pc`; the table there says per test what it proves and what it leaves open
(for instance: 19 of the 54 acknowledged GPU scenes are our inexact interpolation fit, not a psx-spx rule; the pad test uses host buffers; the two
walkers are one author's reading of the formats). D4′ was decided on 2026-10-03 (gate table: D10 confirmed, first milestone title screen + New Game menu through the boot rung, the function-coverage probe is a repo tool); M6 still closes only after the two checks above and a `tools/ci_local.sh` pass. **M6 closed 2026-10-18:** the XA listen (all 20 WAVs and the `pc_xaplay --listen` streams clean) and `pc_padinput --interactive` (all 16 buttons) on 2026-10-17, then the user's `tools/ci_local.sh --pc` on `46d7d492`: PASS, all 14 stages (setup, tools, extract, build, check, hygiene, pc-check, pc-test, pc-san-test, pc-cd, pc-xa, pc-data, pc-gtelib, clean tree), 1,440 s.

**PC bring-up ladder** (M7 climbs it as far as the C closure reaches, M8 finishes it; Redux traces compare at each rung):
(1) the loader and chunk read leave a `ps1ram` image that matches Redux's RAM hashes after the first disc read; (2) a
title-screen frame from the task loop, with stubs; (3) the New Game menu; (4) a first-stage frame; (5) controllable.

**First milestone (D4′, 2026-10-03):** the title screen and the New Game menu, reached through the boot rung first (rung 1 below, "boot" in
`tools/pc/redux_fncov.py`'s output); the first-stage frame comes second. Measured with that tool at `429e228` (asm/C splits and bytes as of that tree; one run, nobody playing, so a lower bound;
`docs/pc-port/function-coverage.md`, "Function coverage"): the **boot rung** needs 85 game functions entered, 67 of them still asm (19,776 bytes); the **title
screen** 249 (215 asm, 79,084 bytes); the **menu** 250 (216 asm, 80,448 bytes: the title plus one function, held 300 vsyncs it adds nothing);
the **first stage** 329 (290 asm, 109,072 bytes). The library functions those runs enter that have no PC HLE: 35 at boot (kernel threads and
events, memory-card set-up, libgte and libsnd set-up, `rsin`/`rcos`), 55 at the title, 61 in the stage; the kernel threads are used as coroutines
(`ChangeTh` entered 282 times during boot, 618 more up to the New Game menu and 1,436 in the stage load and first stage in the default run), which no HLE covers yet.

**Rough timeline:**
- about 1 month to the matching skeleton (M3);
- about 2–4 months to the first native build that runs a title or menu frame (M7 + early M8, no interpreter); a playable first area follows main subsystems 1–6 and the first stage (≈45–85 sessions from the start of M6);
- about 1–2 years to a fully decompiled native port.

Parallel worktrees on overlays shorten the long tail.

**Main EXE order.** Core first; within each subsystem, callees before callers.
1. Entry, main loop, task scheduler, VSync/frame control, memory and string utilities.
2. File table, `Cd_read_comb`, chunk loader and overlay dispatch, XA voices, memory card.
3. Graphics core: ordering-table/double-buffer setup, primitive allocators, TIM/VRAM upload, 2D and fades, text (`Moji*`) and the message system.
4. Fixed-point math and trig, matrices, camera, GTE model renderer, animation.
5. `Game_work`, flags (`Sce_flag_test`), scene and event engine (`EVE_WORK`), sound (`Sound_call`).
6. Player (`PL_WORK`), arms, collision/map, enemy framework (`EM_WORK`), items and shops, sub-screens, title and game over.
7. Debug menu and exception handler last.

**Overlay order.**
1. The 12 SHL overlays (about 83 functions) prove the pipeline.
2. SUPPORT.
3. Duplicate-heavy functions from `dupes.md`.
4. Stages in the gameplay order from `docs/stages.md`, so the native build stays playable from the start of the game.
5. Tiny or test stages last.

**Decision gates.** You are consulted at each one.

| Gate | Decision | When |
|---|---|---|
| D1 | Compiler configuration | M2 (**decided 2026-09-28**: `docs/compiler.md`) |
| D2 | Memory model | M6 (**superseded 2026-10-01**: x86-64 real pointers; the NOBITS window is gone; replaced by D10) |
| D3 | GPU backend | M6 (**decided 2026-10-01**: own `gpu_classic` + own software GP0/GP1 rasterizer; GL/SDL_GPU later behind the same interface) |
| D4 | **Retired.** There is no hybrid. A checkpoint D4′ replaces it: confirm the data model and the M6 exit tests; choose the first PC milestone (title frame / New Game menu / first stage) | End of M6 |
| D4′ | Checkpoint at the end of M6 (**decided 2026-10-03**; exit tests in `docs/pc-port/m6-exit-review.md`, "M6 exit review"): (1) **D10 confirmed as tested**, the per-format relocation fallback stays in the plan as written (no format of the seven walks needed it; the open items are callbacks (R4), overlay-window targets of native overlay objects and the first consumers, none cured by relocation); (2) **first PC milestone: title screen + New Game menu**, reached through the **boot rung first** (rung 0: boot up to the title overlay's load, a `ps1ram` image comparable with Redux's), the first stage second; (3) **the function-coverage probe is a repo tool** (`tools/pc/redux_fncov.py`, `docs/pc-port/function-coverage.md`, "Function coverage"). Measured at `429e228` (asm/C splits and bytes as of that tree), one smoke run in which nobody plays (a lower bound): boot 85 game functions entered (67 asm, 19,776 B), title 249 (215 asm, 79,084 B), menu 250 (216 asm, 80,448 B: held 300 vsyncs it adds nothing beyond the one function, `Title_menu_tabs_draw`, 1,364 B), first stage 329 (290 asm, 109,072 B); library functions entered without a PC HLE: 35 / 55 / 61 | End of M6 |
| D-M7 | M7 mechanisms (**decided 2026-10-03**, from the M7 design study): (1) **kernel threads = ucontext behind a 5-function `pc_coro` API** (ASan fiber annotations, stack unpoison on reuse, guard page); Windows fibers later as a second backend behind the same API; (2) **overlays: all linked into the one PC binary, each overlay's defined symbols prefixed `<id>__NAME` by `objcopy --redefine-syms`, address tables selected by the loaded overlay id, overlay data in `ps1ram` at the window address; st01 first**; (3) **sound before D9: API-boundary libsnd/libspu stubs, no audio**, with two recorded contracts (`SsVabOpenHeadSticky` returns the VAB id; `SsVabTransBodyPartly` returns "not finished", then the id); emulating the VAB-head rewrite is revisited at the title rung only if a probe shows game code reads those fields; (4) **boot-rung functions go FUNCTIONAL first** (a short match attempt, then `#ifdef NON_MATCHING` C with `INCLUDE_ASM` in the `#else`), the byte match later; the Redux RAM page comparison at the boot rung is the equivalence test. Taken as the study's defaults, not asked: memory-card HLE and saves after the title; the boot-rung comparison is exact inside a mask list, `config/pc_ram_excluded.yaml` (written with M7 task 2). Facts behind it: at most 3 live contexts and 282 `ChangeTh` calls at boot (618 more to the menu), ucontext 318 ns per switch (614 ns with the ASan annotations); only 2 sound results are consumed by game code; Redux RAM page hashes are identical run to run at the boot-rung checkpoints (0 of 512 pages differ); 2,947 overlay symbol names are defined in more than one overlay; the title, menu and PRESS START rungs enter st01 code only | M7 |
| D5 | Windows build: MinGW-w64 x86_64 spike (no fixed-address placement) | M11 |
| D6 | Project license | MIT, decided 2026-11-28 |
| D7 | Disc rebuild method (in-place patching vs mkpsxiso) | Only if files grow (**decided 2026-10-01**: keep `ROCK_NEO.EXE` at 825,344 bytes by giving up zero fill after `.bss`, budget 0x13178 bytes; in-place patching stays; mkpsxiso only if a build exceeds the budget) |
| D8 | PC/game boundary: HLE at the Psy-Q API (own platform layer) vs register-level LLE | M6 (**decided 2026-10-01**: HLE at the Psy-Q API, verified by Redux trace-and-compare; library code stays `INCLUDE_ASM`) |
| D9 | libsnd/libspu: **option C (decided 2026-11-05)**: native libsnd HLE + libspu HLE over one shared software SPU; first milestone the game-over jingle vs Redux; details in "Decisions" above and `docs/sound-d9-study.md` | Decided 2026-11-05 |
| D10 | PC data model: how stored PS1 addresses are followed (**decided 2026-10-01**: translate at access with a host-chosen 2 MiB `ps1ram`; a fixed 0x80000000 mapping rejected because it fails under ASan) | M6 (**confirmed at D4′ 2026-10-03** as tested; the per-format relocation fallback stays as written) |

---

## Top risks

| Risk | Mitigation |
|---|---|
| Compiler flags differ per unit | Per-unit `compilers.yaml`; ASPSX fingerprints; widen the matrix after 2 hours stuck |
| gp / `.sdata` pitfalls (main `-G32`, provisional) | `maspsx_hack`; `_gp` = `.sdata` start; gp cases in the M2 corpus; follow open-spyro |
| Archive variants don't round-trip | Hard gate in M1; test fixtures per chunk type |
| Scale: about 9,000 functions, 80% in overlays | Dedupe; `next.py` scoring; FUNCTIONAL tier; parallel worktrees |
| Disc-layout/`PS1_P` discipline is violated (a missed `PS1_P`, a native pointer stored in a `PS1_LAYOUT` object, a growing struct in a byte-sized buffer) | `make pc-check` (`-Wint-to-pointer-cast -Werror`, portability lint, `PS1_LAYOUT` asserts), ASan+UBSan build, range-asserting `ps1_to_host`/`ps1_from_host`, Python reference walks per format |
| Our own platform layer differs from Sony's library in ways the game notices | Trace-and-compare of each HLE function against Redux running the original library; per-subsystem Redux vector tests |
| First playable arrives late (no hybrid) | `closure.py` + `pc_missing_func` stubs make progress measurable per batch; the bring-up ladder; D4′ checkpoint; a narrow hybrid (interpreter on `ps1ram`, native leaf functions) is the fallback to consider at D4′, not planned |
| Equivalence/golden-trace tests need PS1 layout | Keep most state `ps1ram`-backed through M8; generated converters for pointer-bearing structs; hashes are taken over PS1 layout |
| The OT arena exceeds 16 MiB or a primitive buffer lies outside it | `PS1_ARENA_OFF` asserts; the `.psxprim` section; a per-OT arena index in the tag's `len` byte as fallback |
| Subtly wrong AI-written FUNCTIONAL code | Mandatory equivalence tests; your play-tests; `/code-review` |
| Legal slip (asm, assets or SDK files committed) | `.gitignore` + pre-commit/pre-push hooks; rules in `CLAUDE.md` |
| Context loss between sessions | `HANDOFF.md`, docs, small commits, claims file |

## Verification (end to end)

1. **Inputs.** `verify.py` checks the disc hashes. `tools.lock` pins tool sha256s, and the submodules are pinned.
2. **Every commit.** `make check`: SHA-1s of the 2 EXEs, 44 payloads, 205 archives and track 1.
3. **Per function.** `tools/diff.py` or objdiff shows zero diff; `make progress` trends in `docs/progress.csv`.
4. **On the PS1 side** (per milestone, weekly from M5). A PCSX-Redux Lua smoke test boots the shifted and non-matching discs to the title and the first area. It checks RAM predicates on `Game_work` and takes screenshots.
5. **FUNCTIONAL code.**
   - Take RAM, scratchpad and register snapshots from PCSX-Redux (gitignored).
   - Run the original code (in Redux, or optionally in Unicorn) against the native C on the same inputs, and compare memory diffs and return values; the native C runs on a PS1-layout snapshot loaded into `ps1ram` (a generated converter for structures that hold native pointers). These standalone equivalence tests stay; what the hybrid-dropped decision retired is testing a hybrid interpreter against Unicorn.
6. **PC runtime.**
   - **Golden traces:** PCSX-Redux records inputs and key-struct hashes per frame; the PC build replays them and compares.
   - On divergence, bisect by trace position and by function stubs.
   - PC-only ASan+UBSan builds of the test programs, later of the game; `make pc-check` for the portability tripwire.
   - Plus your checklist play-tests at each milestone.
7. **Reproducibility.** `tools/ci_local.sh` (clean worktree → setup → extract → build → check) must pass before a milestone is closed.

## First actions after approval (M0)

1. Copy this plan into the repo as `/home/chris/MML1/docs/PLAN.md`.
2. Create `.gitignore`, the hooks and the skeleton. Commit.
3. You run the `apt install` line from §1.2. I then set up the venv, submodules and `make tools`.
4. Move the disc into `disks/us/` (read-only), extract it with chdman, run `verify.py`, and `dumpsxiso`.
5. Write `CLAUDE.md` v1 and `HANDOFF.md`. Start M1 recon and M2 compiler pinning.
