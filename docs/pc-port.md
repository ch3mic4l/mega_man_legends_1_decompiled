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
make pc-test    # make pc, then build/pc/pc_selftest, pc_gputest and pc_gpusoft (one summary line each: `pc-selftest: PASS (N checks; ...)`,
                # `pc-gputest: PASS (N checks; ...)`, `pc-gpusoft: PASS (N checks)` after a `pc-gpusoft: scene VRAM hash 0x...` line; exit 0/1)
make pc-check   # the separate host-compile + lint check of the game sources (docs/PLAN.md §2.7)
```

None of `pc`, `pc-test` or the SDL3 build runs from `make`, `make check`, `make tools` or `tools/ci_local.sh`
(`make tools` only downloads and unpacks the source tarball). Parallelism is capped at 3 jobs under `nice -n 19` on
purpose: a big parallel build once froze this machine. `ninja -f build/pc/build.ninja libs` builds the archives and the
symbol file without SDL3 (and without a self-test program). `rm -rf build/pc` starts over (SDL3 included: rebuilding it
is slow, so remove `build/pc/obj` and the archives instead to keep it).

Tests that need neither SDL3 nor a built tree: `tests/test_gen_syms.py`, `tests/test_configure_pc.py`,
`tests/test_pc_runtime.py`, `tests/test_pc_gpu.py` and `tests/test_pc_gpusoft.py` (host gcc only; the last two build the GPU
test and the software-GPU test from the sources, also under ASan/UBSan; `test_pc_gpu.py` checks the macro bodies as
preprocessed text).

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

**Limits:** the BIOS is OpenBIOS, so the words that the original BIOS part of `ResetGraph` adds (`gp0 000976d0`, the first
GP1(04h)) are not the original's; GPUREAD replies are not logged; the game is not booted (the EXE is entered at its crt0 and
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
* **`ResetGraph`**: the condition for GPU versions other than 2 is unmeasured; the BIOS part (OpenBIOS) is not the original's.
* **`DrawSync`** while busy (1, or the number queued, then 0 after the blocking `DrawSync(0)`) is a fact about the original
  that the HLE cannot show; it never sees a busy GPU.
* **GPUREAD** replies and **`StoreImage`/`MoveImage`/`ClearImage`** are unmeasured.
* The measured rules are fitted to the argument grids in `redux_libgpu.py` (4600 steps); a case outside the grid (extreme
  `ofs`, mixed odd widths) is covered only by the formula's fit.

`gpu_soft_display()` holds the result (nothing is presented yet).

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
