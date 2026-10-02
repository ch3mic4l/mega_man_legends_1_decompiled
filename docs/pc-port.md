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
is the terminator, drawn from `ot`. `ClearOTagR(ot, n)` is **reverse**: `ot[i]` links to `ot[i - 1]`, `ot[0]` is the terminator,
drawn from `ot + n - 1` (what the GPU-OTC DMA channel writes). All entries get length 0. Source: psx-spx (DMA channel 6, "OTC": the list is built from the highest address down, the last word written is
0x00FFFFFF) for the reverse form; for the forward form an unverified choice (no library documentation was read): an n-entry table linked
upward and terminated at the end, the form LOGO's `ClearOTag(ot, 8)` tables drawn from `ot[0]` imply. Not yet compared against Redux (trace-and-compare, PLAN §2.7 item 5). An `ot` that is not a 4-aligned range of `n >= 1`
words inside the arena is `ps1_fatal`. `DrawOTag(ot)` calls the walker.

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
round 3 compares VRAM with PCSX-Redux on synthetic scenes. Written from psx-spx (the GPU pages: rendering attributes,
polygon/line/rectangle commands, memory transfer commands, other commands, display control, status register, versions,
texture caching, and the CDROM file formats page for the TIM layout) and nothing else; psx-spx gives no rasterizer
arithmetic, so the choices below are ours and round 3 measures them. The GPU modelled is the late retail one (GP1(10h)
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
are 11-bit signed plus the drawing offset; the draw area is inclusive; the primitive's size limit (an edge beyond 1023
horizontally or 511 vertically is not drawn, counted in `dropped_size`); semi-transparency (the four ABR modes on 5-bit
channels); the mask bit (set while drawing, check before writing, for the drawing commands and both copies); ordered
dithering with psx-spx's matrix (Gouraud polygons, modulated textured polygons and all lines; flat polygons, raw textured
polygons and every rectangle are not dithered); 24-bit
to 15-bit by `>> 3` after the dither. The fill ignores area, offset and mask (x rounded down to a multiple of 16, the
width up to one; width 400h is a whole row, 0 or height 0 nothing); the transfers wrap at the VRAM edges without carry.

**Choices where psx-spx is silent or ambiguous** (each is a `CHOICE` comment in `gpu_soft.c`):
1. Triangle sampling: a pixel at its integer position; drawn when inside or on a top or left edge, never on a bottom or
   right edge (so the two triangles of a quad cover the shared diagonal exactly once). Edge functions in 64 bits.
2. Interpolation: exact barycentric integers, round-half-up (`floor((2 * sum + area) / (2 * area))`); a flat colour is
   exact and a linear ramp over integer vertices is exact where it is an integer. The hardware's own fixed-point
   stepping is not modelled (round 3 will show how far this is from Redux).
3. Lines: a DDA along the major axis, `n = max(|dx|, |dy|)`, the minor coordinate and colours `a + round-half-up(d * i / n)`;
   both end pixels drawn; a line of two equal vertices is one pixel in the first colour.
4. The draw area's right/bottom coordinates are inclusive.
5. A quad is the triangles 0,1,2 and 1,2,3, each size-checked on its own three edges, so an oversize triangle does not take
   the other with it (vertices 0 and 3 are never compared).
6. B/2+F/2 is `(B+F) >> 1` (one rounding), F/4 is `F >> 2`.
7. VRAM→VRAM copy reads the whole source rectangle before writing, so an overlapping copy is direction-independent.
8. The size fields of the rectangles and copies are masked as psx-spx says (`& 3FFh`, `& 1FFh`), a masked 0 is the
   maximum for the copies and nothing for the rectangles.
9. Interlace field bit 13 is not tracked with interlace on; GP1(09h) (VRAM size) is ignored (1 MB).
10. Draw to display area (GP0(E1h) bit 10, DFE) is stored and shown in GPUSTAT bit 10, but there is no display-area write
    protection: drawing inside the displayed region writes the same pixels with DFE clear or set. psx-spx's DFE definition
    describes a prohibition while its draw-to-display page questions the hardware behaviour; the round-3 comparison with
    PCSX-Redux decides. Implementing a protection is not wanted. Pinned by `test_draw_to_display`.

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
11. The texel coordinates of a pixel are interpolated like the colours (barycentric, round-half-up, at the integer position),
    so a 1:1 mapping of an axis-aligned quad is exact and a 2:1 minification samples `(d + 1) >> 1`. The hardware steps
    fixed-point u/v along edges and scanlines; round 3 measures how far that is.
12. A 5-bit texel channel `c` enters the modulation as `c << 3` (8-bit), the product is `>> 7` (floor), saturated at 255, then
    dithered (if it is) and shifted `>> 3`: a colour of 80h without dither returns `c` exactly.
13. Dithering: modulated polygons, flat or Gouraud, dither when E1h says so; raw ones never (also with the Gouraud bit set,
    whose colours a raw texture ignores). Rectangles never dither.
14. E1h bit 11 (the 512-line page half) is ignored: the VRAM is 1 MB and GP1(09h) is not modelled.
15. A clipped rectangle keeps the texel coordinates of its own corner: pixel `(x, y)` reads `(U ± (x - x0), V ± (y - y0))` with
    x0, y0 the unclipped corner.
16. **Texture cache: not modelled.** psx-spx describes a 2 KB texture cache and a CLUT cache (flushed by GP0(01h) and by page
    changes); this renderer reads VRAM afresh for every pixel, so a texture or CLUT overwritten without a cache flush
    shows its new content at once where the hardware may still use stale entries. Round 3 will say whether that matters.

**Test** (`build/pc/pc_gpusoft`, `src/pc/gpusoft/gpusoft.c`; `tests/test_pc_gpusoft.py` builds and runs it, also under
ASan/UBSan): expected values worked out by hand from psx-spx, then compared pixel by pixel: GP1 and GPUSTAT, the length of
every command byte 00h..FFh (each with its exact words and a sentinel after it) and the class counters, polylines and their
terminator, the overrun paths, fill rounding and wrap, triangles (the top-left rule, all six vertex orders, a shared edge
covered once), quads, a Gouraud ramp with and without dither, the four semi-transparency modes, the mask bit, draw area,
offset and size limits, lines and polylines, every rectangle size, the three transfers (wrap, split data phase, overlap),
and one end-to-end scene: `ClearOTagR` + `addPrim` of hand-made packets (a `P_TAG` and raw words) drawn by `DrawOTag`
through the installed sink. It prints the scene's VRAM hash (`pc-gpusoft: scene VRAM hash 0x...`, `5f44497b`: unchanged by
round 2), the seed for round 3. Round 2 adds, in the same program: 4-bit/8-bit/15-bit texels with CLUT rows and the transparent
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
`pc-gpusoft: exit-test-1 scene VRAM hash 0x4dd49c95`, the second seed for round 3.

## libgpu HLE

`src/pc/psyq/libgpu.c` implements, natively, the libgpu calls the game's C makes (and `StoreImage`, `MoveImage`,
`ClearImage`, `AddPrim`, cheap); the primitive types and `set*`/`get*` macros are in `include/psyq/libgpu.h` for both
platforms (sizes `STATIC_ASSERT`ed: `POLY_*`, `LINE_*`, `SPRT*`, `TILE*`, `DR_MODE/AREA/OFFSET/TWIN/MOVE/ENV`, `RECT`,
`DRAWENV` 92, `DISPENV` 20). Model: every call acts at once on the software GPU's GP0/GP1 ports, so a call has taken effect
when it returns and there is no pending state: `DrawSync` returns 0, and a `DrawOTag` after a `PutDrawEnv` simply sees the
new state. (The library may queue the environment; whether a game can tell is a question for round 3.) Sources: psx-spx's
GP0/GP1 command formats for every word emitted, and the game's own use of the calls (`src/logo/main.c`). **No public
documentation of the library's calls was read**, so nothing here is "documented behaviour": each behaviour and default
below, and every layout fact marked unverified in "Layout facts", is **our choice**, and **round 3 must compare each against
PCSX-Redux running the original library** (the GP0/GP1 words emitted, and the resulting VRAM/GPUSTAT).

### Layout facts (`DRAWENV`, `DISPENV`, `DR_ENV`)

Evidence actually available, and nothing else is claimed:

* **Observed in the game** (`LogoBuf`, `src/logo/main.c`): `func_800109F8` passes `buf` to `SetDefDispEnv` and `buf + 0x14` to
  `SetDefDrawEnv`, so a `DISPENV` fits in 0x14 bytes and the `DRAWENV` starts at +0x14. The ordering table is at `buf + 0x70`,
  so a `DRAWENV` fits in 0x5C = 92 bytes. `func_80010AC4` stores a halfword at `buf + 0xA` (`DISPENV` + 0xA) and six bytes at
  `buf + 0x2A..0x2F` (`DRAWENV` + 0x16..0x1B: the third is set to 1, the other five to 0). `func_800107E8` calls `PutDispEnv(buf)` and `PutDrawEnv(buf + 0x14)`. That is the whole of it.
* **psx-spx**: the hardware words only (GP0 E1h..E6h, GP1 05h..08h, the texture-window and drawing-offset formats). It does
  not describe the library's C structures.
* **Unverified choices** (ours; they agree with the observations above but are not established by them): the member order and
  offsets (`clip` 0, `ofs` 8, `tw` 0xC, `tpage` 0x14, `dtd`/`dfe`/`isbg`/`r0`/`g0`/`b0` at 0x16..0x1B, `dr_env` at 0x1C;
  `disp` 0, `screen` 8, `isinter` 0x10, `isrgb24` 0x11), which of the six bytes is which, `DR_ENV`'s capacity (tag + 15 words,
  chosen because it makes the total 92; `PutDrawEnv` needs at most 8 words), the meaning of every field as `PutDrawEnv` and
  `PutDispEnv` use it, and the `SetDef*Env` defaults. Only the offsets in the first bullet are touched by game code today, so
  no PC behaviour of the game depends on the rest yet, but new code and part 3's comparisons do.

Part 3 list (Redux running the original library): the layouts above (feed `SetDefDrawEnv`/`SetDefDispEnv`/`PutDrawEnv`/
`PutDispEnv` known values and compare the emitted words and the memory image of the environments, including where `isinter`,
`isrgb24`, the six bytes and the `dr_env` packet sit and how many words it holds), the defaults, and the rows of the next
table.

### Calls

| Call | What it does here | Open question for round 3 |
|---|---|---|
| `GetTPage(tp, abr, x, y)` / `GetClut(x, y)` / `getTPage` / `getClut` | `tp << 7 \| abr << 5 \| (y & 100h) >> 4 \| (x & 3FFh) >> 6 \| (y & 200h) << 2`; `y << 6 \| (x >> 4) & 3Fh` | the exact masks for out-of-range arguments |
| `SetSemiTrans(p, abe)` / `setSemiTrans` / `setShadeTex` | set/clear bit 1 / bit 0 of the command byte | none expected |
| `SetTile(p)` | `setTile`: length 3, code 60h | none |
| `SetDrawMove(p, rect, x, y)` | 5 words: GP0(01h), GP0(80h), source xy, destination xy, size wh | whether the library emits the 01h first and its tag length |
| `SetDrawMode(p, dfe, dtd, tpage, tw)` | 2 words: GP0(E1h) (tpage bits 0-8 and 11, dtd bit 9, dfe bit 10), then GP0(E2h) from `tw` (mask `(~(size - 1) & FFh) / 8`, offset `(pos & FFh) / 8`), or GP0(00h) if `tw` is NULL (the window stays) | the NOP/E2h word with `tw` NULL; the window formula for non-powers of two |
| `SetDrawArea(p, rect)` | 2 words: GP0(E3h) top left, GP0(E4h) bottom right inclusive (`x + w - 1`, `y + h - 1`) | none expected |
| `LoadImage(rect, p)` | GP0(A0h), xy, wh, then `w * h` halfwords from the host pointer `p` (any alignment) in chunks of 256 words; an odd last word is padded with 0; `w` or `h` <= 0 does nothing; larger than VRAM is fatal | empty-rectangle behaviour |
| `StoreImage(rect, p)` / `MoveImage(rect, x, y)` / `ClearImage(rect, r, g, b)` | GP0(C0h) and reads through GPUREAD / GP0(80h) / GP0(02h) | not called by the game |
| `DrawSync(mode)` | returns 0 | what the original returns while the GPU is busy, and with `mode` 1 |
| `ResetGraph(mode)` | mode 1: GP1(01h); any other: GP1(00h) | what modes 0, 3 and 5 reset in the original (display, DMA, VRAM) |
| `SetDispMask(mask)` | GP1(03h): display on for a nonzero mask | none expected |
| `SetDefDrawEnv(env, x, y, w, h)` | zero the 92 bytes; clip = (x, y, w, h), offset = (x, y), tpage 0Ah, dtd 1, dfe 1, isbg 0, no window | the defaults (tpage, dtd, dfe, offset) |
| `SetDefDispEnv(env, x, y, w, h)` | zero the 20 bytes; disp = (x, y, w, h), screen = (0, 0, 256, 240) | the defaults |
| `PutDrawEnv(env)` | builds `env->dr_env` and feeds it to GP0 at once: E1h (tpage bits 0-8 and 11, dtd, dfe), E2h (the window, or no window when `tw.w` or `tw.h` is 0), E3h/E4h (clip), E5h (offset), then, only if `isbg`, GP0(02h) filling the clip rectangle with (r0, g0, b0); never E6h; tag length 5 or 8 | whether the library draws the background with a fill or a tile, the order of the packets, whether it also writes E6h, and whether it is delayed until the next `DrawSync`/`DrawOTag` |
| `PutDispEnv(env)` | GP1(05h) start (disp.x, disp.y); GP1(06h) X1 = the NTSC full-screen value for the width (256: 590, 320: 600, 512: 615, 640: 620, 368: 539) + screen.x * cycles-per-pixel (10, 8, 5, 4, 7), X2 = X1 + 2560 (2688 for 368) * screen.w / 256; GP1(07h) Y1 = 10h + screen.y, Y2 = Y1 + screen.h (screen.w/h 0 count as 256/240); GP1(08h) the width code (HDS/HDS2), VDS when interlaced and disp.h > 256, 24-bit and interlace flags, NTSC; any other width is fatal | all the numbers: the library's X1/X2/Y1/Y2, PAL, whether it sends 08h before 05h |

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
