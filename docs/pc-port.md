# The native PC build (M6)

How to build and test the PC side, what `build/pc/` holds, and the rules of the data-symbol model and the address
translation. The design and its reasons are in `docs/PLAN.md` §2.7; this file is the working description of what
exists. Nothing here runs a game function yet (M7); the M6 task 2 skeleton proves the build plumbing, the data-symbol
model and the translation, and task 3 adds the ordering-table layer (libgpu macros, the walker, the Psy-Q OT functions).

## Build and test

```
make            # first: the PC build reads the matching build's unit settings and symbol table
make tools      # first time: also unpacks the pinned SDL3 source to bin/sdl3-src (tools/tools.lock, `sdl3-src`)
make pc         # configure_pc.py -> build/pc/build.ninja, then `nice -n 19 ninja -j3` (SDL3 first time: minutes)
make pc-test    # make pc, then build/pc/pc_selftest and build/pc/pc_gputest (one line each: `pc-selftest: PASS (N checks; ...)`,
                # `pc-gputest: PASS (N checks; ...)`; exit 0/1)
make pc-check   # the separate host-compile + lint check of the game sources (docs/PLAN.md §2.7)
```

None of `pc`, `pc-test` or the SDL3 build runs from `make`, `make check`, `make tools` or `tools/ci_local.sh`
(`make tools` only downloads and unpacks the source tarball). Parallelism is capped at 3 jobs under `nice -n 19` on
purpose: a big parallel build once froze this machine. `ninja -f build/pc/build.ninja libs` builds the archives and the
symbol file without SDL3 (and without a self-test program). `rm -rf build/pc` starts over (SDL3 included: rebuilding it
is slow, so remove `build/pc/obj` and the archives instead to keep it).

Tests that need neither SDL3 nor a built tree: `tests/test_gen_syms.py`, `tests/test_configure_pc.py`,
`tests/test_pc_runtime.py`, `tests/test_pc_gpu.py` (host gcc only; the last one builds the GPU test from the sources, also
under ASan/UBSan, and checks the macro bodies as preprocessed text).

## What is in `build/pc/`

| Path | What |
|---|---|
| `build.ninja` | `tools/pc/configure_pc.py`'s output (own generator, apart from `configure.py`) |
| `obj/<src path>.o` | one object per PC-built `src/**/*.c` (LOGO's is not built) |
| `libgame.a` | the game objects (`src/main`, `src/ovl`): an archive, so an object enters a link only when something references it |
| `libpcrt.a` | the runtime, `src/pc/**` except `selftest/` and `gputest/`: `runtime/ps1ram.c`, `gpu/gpu_classic.c`, `psyq/libgpu.c` |
| `syms.ld` | `tools/pc/gen_syms.py`'s output: the data symbols (below); names and addresses only, never committed |
| `sdl3/` | SDL3's CMake build tree; `sdl3/install/` has the headers, `lib/libSDL3.a`, `lib/pkgconfig/sdl3.pc` |
| `pc_selftest` | the self-test program (`src/pc/selftest/`) |
| `pc_gputest` | the GPU test program (`src/pc/gputest/`): `libpcrt.a` and `arena.ld` only, no SDL3, no game code |

Compiler: host `gcc -m64 -O2 -g -DVERSION_PC -DNON_MATCHING -funsigned-char -fno-strict-aliasing -fwrapv -fno-pie
-fcommon -fdata-sections -ffunction-sections` plus, for a game source, the preprocessor flags of its unit
(`config/compilers.yaml`, derived by `pc_check.gcc_flags`: `-Iinclude`, `VERSION_US` replaced by `VERSION_PC`,
`-undef`/`-nostdinc` dropped). Warnings: game sources `-Wall` minus the unused-variable family, with the two cast warnings
(`-Wint-to-pointer-cast`, `-Wpointer-to-int-cast`) as errors; the runtime (`-Iinclude -Isrc/pc/runtime -Isrc/pc/gpu`) and the two test programs `-Wall -Wextra -Werror`.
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

## The self-test

`build/pc/pc_selftest` (`src/pc/selftest/selftest.c`) checks: the round trips and range errors of both translation
functions (the error path through the hook, and the default `abort()` in a forked child with the message on stderr); that
`Game_stage` and `D_800C3560` (two symbols from `syms.ld`) are at `ps1ram` plus their PS1 offset and `PS1_P`/`PS1_A`
agree with them; that a `PRIM_BUF` lands in the arena behind `ps1ram` and the arena is within 16 MiB; and that SDL3 is
linked and `SDL_Init` works headless (SDL's `dummy` video and audio drivers, no window). The test program must not define
a game data symbol (it is not an input of `gen_syms.py`).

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
is the terminator, drawn from `ot`. `ClearOTagR(ot, n)` is **reverse**: `ot[i]` links to `ot[i - 1]`, `ot[0]` is the terminator,
drawn from `ot + n - 1` (what the GPU-OTC DMA channel writes). All entries get length 0. Source: psx-spx (DMA channel 6, "OTC": the list is built from the highest address down, the last word written is
0x00FFFFFF) for the reverse form; for the forward form the Psy-Q library's documented behaviour (an n-entry table linked
upward and terminated at the end), consistent with LOGO's `ClearOTag(ot, 8)` tables drawn from `ot[0]`. Not yet compared against Redux (trace-and-compare, PLAN §2.7 item 5). An `ot` that is not a 4-aligned range of `n >= 1`
words inside the arena is `ps1_fatal`. `DrawOTag(ot)` calls the walker.

**Walker** (`src/pc/gpu/gpu_classic.c`, `gpu_classic.h`): `gpu_walk_ot(ot)` follows `g_arena + (tag & PSX_TAG_ADDR_MASK)` from the
tag `ot` points at until `PSX_OT_END`; a tag of length 0 (an ordering-table entry) is skipped, any other hands the
`len` words after its tag to the **sink** `void sink(const u32 *words, u32 count, void *user)` (`words[0]` is the GPU command
word; the pointer is into the arena and valid during the call), in chain order, and the call returns the number of primitives
delivered. `gpu_set_prim_sink(sink, user)` installs a sink (NULL: the default, which counts and drops; the counters are
`gpu_default_sink_stats` / `_reset`); it returns the previous one. The rasterizer of task 5 will install itself there. Fatal
(`ps1_fatal`, naming the tag's arena offset): an `ot` outside the arena or misaligned, a link at or past the arena end or not
4-aligned, a primitive whose words run past the arena, a chain with more tags than the arena has words (a cycle).

**The GPU test** (`build/pc/pc_gputest`, `src/pc/gputest/gputest.c`): the `P_TAG` bitfield against the walker's mask and shift;
`ClearOTag`/`ClearOTagR` chains; `addPrim`, `addPrims`, `catPrim`, `termPrim`, `isendprim` in tables in a `PRIM_BUF` buffer and
in `ps1ram`, primitives in either (all four combinations, and chains that cross between them); walk order and delivered
words; `DrawOTag` into the default and an installed sink; every fatal path through the fatal hook.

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
classic body, mask body); a macro that `libgpu.h` defines and no row uses fails the coverage test. A new `PS1_P`/`PS1_A` shape
is a `Pair` in `P_PAIRS`. The snippets are synthetic C; they live under `tests/`, outside the literal lint of `make pc-check`.

Real code converted so far (M6 task 4): the loader's two EXE address tables (`Cd_enqueue_4_id`, `func_8001D648`; `D_80088F9C`,
`D_80088EF8`) and the `D_80089EAC` table (`func_80037604`) are `u32` tables followed with `PS1_P`: C1, because they are
initialised data in the EXE that is only read. `func_8005E9F8` is the first function that builds an ordering-table link
(`addPrim`). Not converted, on purpose: pointers the game creates and moves at run time stay pointers (C2/C8, acknowledged in
`config/pc_lint_acknowledged.yaml`): the record-stack cursor `D_80098A80`, the slot `D_800AD15C` that holds a computed
pointer into `D_800821F8`, and the read-destination cursor `D_800987A4` (advanced by the read callbacks; the only enqueuer
of a destination, `Cd_enqueue_1`, has no caller in the code, so no disc/EXE origin is known), besides `Cd_cur_request`,
`Cd_request_tail`, `D_80087670` and `D_80098938`.
