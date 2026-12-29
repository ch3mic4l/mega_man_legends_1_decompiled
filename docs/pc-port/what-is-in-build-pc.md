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

