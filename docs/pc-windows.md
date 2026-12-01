# The Windows build (M11 D5 spike, m7-winspike1, 2026-11-30)

The PC port cross-compiled from Linux with MinGW-w64 for Windows x86-64, and run natively on a Windows 11 PC (Intel i5-1135G7)
over ssh. This page records what the spike landed, what builds and runs, every Linux-only dependency found with its fix or plan,
measured times, and a proposed M11 task list. The PS1 build is untouched (`make check` byte-identical on every commit); the Linux
PC build is unchanged (its `build/pc/build.ninja` is byte-identical, and its selftest and threadtest pass as before).

## Toolchain

- **MinGW-w64, GCC 13.2 (posix threads), binutils 2.41.90, CRT 11.0.1**: Ubuntu noble's seven packages, unpacked without root by
  `tools/pc/win/mingw_install.sh PREFIX` (pinned sha256; idempotent: a `.installed` stamp names the versions). The default PREFIX of
  the build is `bin/mingw-w64` (gitignored; `MML_MINGW` overrides). A copy is installed on the farm at
  `/farm/home/chris/tools/mingw-w64` (farm job, 1 min 41 s).
- No apt package, no sudo, no Windows-side compiler: everything is built on Linux and copied to the PC.
- **libchdr and SDL3** are cross-built from the same pinned sources the Linux build uses by `tools/pc/win/build_deps_win.py`
  (CMake with `CMAKE_SYSTEM_NAME=Windows`, static libraries), into `build/win/chdr` and `build/win/sdl3`.

## Building

```
make && make pc                                          # the Windows build reuses build/pc's syms.ld and closure stubs
tools/pc/win/mingw_install.sh bin/mingw-w64              # once
.venv/bin/python tools/pc/win/configure_win.py           # writes build/win/build.ninja
nice ninja -f build/win/build.ninja -j16                 # build/win/*.exe
MML_WIN_HOST=user@host .venv/bin/python tools/pc/win/run_remote.py --tests --game
```

`configure_win.py` uses `configure_pc.py`'s source lists and flags, with the differences its docstring lists: MinGW's tools, no
`-fno-pie`, `-D__USE_MINGW_ANSI_STDIO=1 -Wno-format -mcmodel=small`, the Psy-Q `EnterCriticalSection`/`ExitCriticalSection` renamed
(they collide with kernel32's), `src/pc/win/posix_compat.h` force-included, `src/pc/win/*.c` in place of the card host and the Jev
link, `-static` links with `-mconsole`. The overlays go through `tools/pc/win/ovl_link_win.py` (ovl_link.py with MinGW's ld, objcopy
and nm). The text outputs of two generators that read ELF objects only (`syms.ld` from gen_syms.py, the closure's C files from
closure.py) are taken from the Linux build: they are the same for the same sources.

## What builds and what runs

| Program | Builds | Native run on the PC (`run_remote.py --tests --game`) |
|---|---|---|
| `libpcrt.a`, `libgame.a`, `libpcovl.a`, `libpcstubs.a` | yes (all 226 game sources, all overlays) | |
| `pc_selftest.exe` | yes | **PASS (1095 checks)**; skipped: the abort cases and the WAV signal-end cases (fork), the WAV path rule's symlink case |
| `pc_threadtest.exe` | yes | **PASS (619 checks)**; skipped: the guard-page cases (fork) |
| `pc_gtetest.exe` | yes | **PASS (830 checks)** |
| `pc_datatest.exe` | yes | **PASS (146 checks)** |
| `pc_sputest.exe` | yes | **PASS (8356 checks)** |
| `pc_game.exe` (27 MB) | yes, without the ImGui launcher | **boots to the title headless**: with `--ramhash` the log (6 checkpoints, title window 0x14 at vblank 377) is byte-identical to Linux's; frame dumps at vblanks 300, 1200 and 6000 are byte-identical to Linux's |
| `pc_functest` | no | its build weakens symbols with objcopy and wraps callees with `ld --wrap` (ELF semantics): an M11 task |
| other test programs (gputest, cardtest, xatest, ...) | not configured | M11 |

The exact remote commands are those `run_remote.py` prints, for example
`ssh user@host "cd /d C:\mml && bin\pc_selftest.exe"` and
`ssh user@host "cd /d C:\mml && ... set SDL_VIDEO_DRIVER=dummy&& set SDL_AUDIO_DRIVER=dummy&& bin\pc_game.exe --play --headless --no-card1 --no-card2 --no-audio --frames 3000 --chd disks/MEGAMAN_LEGENDS.chd --ramhash build/winrun.hash"`.
Not tried: a window, real audio output, a pad, memory cards (refused with a message naming `--no-card1`).

## Dependencies on Linux, with their fix or plan

| # | Linux-only dependency | Fix landed in the spike | Plan (M11) |
|---|---|---|---|
| 1 | `long` is 64 bits (`STG_OFF`'s pointer-to-`long` cast; 4,805 errors under LLP64) | `STG_OFF` PC arm: `__builtin_offsetof` (stgrec.h, plwork.h, support.h; PS1 tokens unchanged) | audit other `long` uses with a lint (none failed to compile) |
| 2 | ELF section syntax `@nobits` (`ps1ram`, `PRIM_BUF`) | `PC_NOBITS_SECTION` in ps1ptr.h (`"bw"` on PE/COFF); `arena.ld`'s INSERT AFTER works unchanged | none |
| 3 | `ucontext` + `mmap` coroutines | coro.c Windows backend: a hand-written x86-64 context switch (Win64 callee-saved registers, xmm6-15, MXCSR, x87 control word) on a VirtualAlloc'd stack with a guard page; the TEB's stack bounds are swapped with the stack | SEH unwinding across coroutine stacks is not needed today; a crash handler would need it |
| 4 | weak symbols pull archive members (the missing-function stubs) | the stubs are plain definitions on Windows (`PC_MISSING_STUB`) | none while no test overrides one (see 22) |
| 5 | `__start_`/`__stop_` section bounds (missing-function attribution) | placeholders; the attribution check compares nothing on Windows | a linker-script symbol pair or a registry table |
| 6 | `execinfo.h` backtrace | a stub returning no frames | `CaptureStackBackTrace` + `SymFromAddr` |
| 7 | `fork` (abort, guard-page, WAV signal-end test cases) | those cases are skipped on Windows with a printed line | a child-process mode: the test re-runs itself with `CreateProcess` and an argument naming the case |
| 8 | symbolic links, `lstat`, `O_NOFOLLOW` (output path rules) | output paths refuse reparse components with `GetFileAttributesW`; checked opens use `FILE_FLAG_OPEN_REPARSE_POINT` and compare `GetFinalPathNameByHandleW`; the WAV junction case runs | implemented for output confinement (winpaths1); link creation by the POSIX shim remains unsupported |
| 9 | files are binary | `O_NOFOLLOW`/`O_CLOEXEC` carry `_O_BINARY` (every runtime `open` names one), `binmode.o` for stdio | none |
| 10 | `stat` reflects writes at once; file identity; replacement rename | size via handle; output identity uses full volume serial + 64-bit index from `GetFileInformationByHandle`, including the RAM writer's temporary before publication; rename uses `MoveFileEx(REPLACE_EXISTING)` | implemented for output identity (winpaths1); CRT `st_ino` remains folded metadata, never the output identity |
| 11 | C11 `fopen` mode `"x"` (player config) | `pc_win_fopen` maps it to `O_CREAT\|O_EXCL` | none |
| 12 | `pwrite`, `getline`, `setenv`, `mkdir(path, mode)`, `fsync`, `fchmod`, `realpath`, `NAME_MAX`, `geteuid` | `pwrite` reopens a separate asynchronous handle and uses `WriteFile` + `OVERLAPPED` offsets; `realpath` preserves the drive and refuses reparse components; other shims as before | offset and cursor controls run natively (winpaths1); modes/ownership retain the spike limitations |
| 13 | `/proc/self/maps` (threadtest's leak check) | `pc_win_mapped_bytes`: a VirtualQuery walk | none |
| 14 | glibc printf (`%zu`, `%p` with `0x`) | `-D__USE_MINGW_ANSI_STDIO=1`; `ps1_from_host` prints `%#llx` | `-Wno-format` hides format checks on Windows only: keep the Linux build's checks as the gate |
| 15 | Psy-Q names clash with Win32 (`EnterCriticalSection`, `ExitCriticalSection`; `OpenEvent` in a TU that includes `windows.h`) | `-D` renames on Windows; no Psy-Q-facing TU includes `windows.h` | keep the rule; a lint for `windows.h` outside `src/pc/win` |
| 16 | the medium code model's `.refptr` stubs break the overlay merge | `-mcmodel=small` | none |
| 17 | memory card host (flock, signals) | `card_host_win.c` refuses card files (`--no-card1`) | port to `LockFileEx`; the atomic-replace rules of docs/pc-card.md map to `ReplaceFile` |
| 18 | the Jev link (FIFOs, `poll`) | `jev_link_win.c` refuses `--jev-live` | named pipes, or leave Linux-only (a developer tool) |
| 19 | player paths from `HOME`/XDG | absolute XDG then HOME as before; with HOME absent, `SHGetKnownFolderPath(FOLDERID_RoamingAppData)` supplies `mml-pc/config.ini` and the data directory | native HOME-set and HOME-cleared runs recorded below (winpaths1) |
| 20 | `PC_REPO_ROOT` is a compile-time absolute Linux path | Windows game data root is the executable directory, overridden by `--data-root DIR`; bundled `disks/us` takes priority over the saved disc default; Linux keeps `PC_REPO_ROOT` | native relocated and explicit-root title hashes compared with Linux (winpaths1) |
| 21 | the generators `gen_syms.py` and `closure.py` read ELF | the Windows build reuses the Linux build's outputs | read `nm` output so a Windows-only tree configures alone |
| 22 | `pc_functest`: objcopy `--weaken-symbol`, `--add-symbol` aliases, `ld --wrap` | not built | COFF weak externals need a default definition: build each double as a separate object instead of weakening, or keep functest Linux-only (it tests C, not the platform) |
| 23 | the ImGui launcher (`-DPC_GAME_LAUNCHER`) | `pc_game.exe` built without it (`--launcher`/`--no-launcher` unknown) | cross-build ImGui (C++, the same CMake route as SDL3) |
| 24 | dummy video/audio only tested | none | a window, WASAPI audio and an XInput pad on the PC (a user check) |
| 25 | `ld` warns "stripping non-representable symbol" (absolute `syms.ld` symbols in a PE image) | harmless (symbols are resolved; only the symbol table drops them) | none |

## Measured times (2026-11-30)

| Step | Time |
|---|---|
| `mingw_install.sh` (download + unpack, 449 MB installed) | about 3 s here; 1 min 41 s as a farm job |
| `build_deps_win.py chdr` / `sdl3` | 4 s / 33 s |
| `ninja -f build/win/build.ninja` from clean (after the deps) | about 37 s at -j16 |
| relink after one runtime source changes | about 8 s |
| `run_remote.py --tests --game` (copy 6 programs, 5 tests, the 3000-frame ramhash run on both sides) | 6 s |
| copy the disc image (217 MB) to the PC | 2 s on the LAN |

| Program | Windows (i5-1135G7) | Linux (this host) |
|---|---|---|
| `pc_selftest` | 1.37 s (fork cases skipped) | 4.48 s |
| `pc_threadtest` | 0.05 s (guard-page cases skipped) | 2.51 s |
| `pc_sputest` | 0.81 s | 0.74 s |
| `pc_game --play --headless ... --frames 6000` | 24.2 s | 19.3 s |

## Proposed M11 task list (ordered)

| # | Task | Size |
|---|---|---|
| 1 | Make the Windows configure standalone: read symbols with `nm` in gen_syms.py/closure.py (dependency 21); a `make win` target and a `make win-check` that only cross-compiles | M (1 day) |
| 2 | Run `pc_game.exe` windowed on the PC: SDL video, WASAPI audio, a pad; the user's first look (dependency 24) | S (half a day + user check) |
| 3 | The ImGui launcher in the Windows build (dependency 23) | S |
| 4 | Memory cards on Windows: `card_host` with `LockFileEx`/`ReplaceFile` and the cardtest program (dependency 17) | M |
| 5 | Data root and player paths (dependencies 19, 20): implemented by winpaths1; native portable and explicit roots, HOME and AppData checked below | S |
| 6 | Output reparse refusal, full file identity, and offset writes (dependencies 8, 10, 12): implemented by winpaths1; WAV junction and synthetic native controls below | S |
| 7 | Child-process test mode for the fork cases (dependency 7) and the remaining test programs (gputest, cardtest, xatest, ...) on Windows | M |
| 8 | Release replay on Windows: `release_check` milestones through `run_remote.py`, comparing ramhash logs with Linux's | M |
| 9 | `pc_functest` on Windows, or a recorded decision to keep it Linux-only (dependency 22) | M (or a ruling) |
| 10 | Packaging: a zip with `pc_game.exe`, licences and a first-run notice; backtraces (dependency 6) | S |

## Runtime paths and output checks (m7-winpaths1 r1)

The Windows game finds `disks/us/MML.cue` or `disks/us/MEGAMAN_LEGENDS.chd` beside its executable. `--data-root DIR` overrides that
root before input and output options are resolved; output files still belong under its existing `build/` directory. Explicit `--cue` or
`--chd` keeps priority. Linux's compile-time root and HOME/XDG defaults are unchanged. Absolute XDG paths still take priority on Windows;
with no HOME, config and player data use the roaming AppData `mml-pc` directory. The root and config name are printed at startup.

Native verification on 2026-12-01 (task folder moved from the initial drive-root folder to `C:\MML1\mml-winpaths1`, per the user):

```sh
.venv/bin/python tools/pc/win/configure_win.py --repo-root /MML1/mml-winpaths1
ninja -f build/win/build.ninja -j8
.venv/bin/python tools/pc/win/run_remote.py --no-build --tests --paths --dir 'C:\MML1\mml-winpaths1'
```

`--paths` runs only synthetic filesystem controls and two headless title runs using the user's read-only disc copy. It copies the game to
`C:\MML1\mml-winpaths1\portable\pc_game.exe`, puts the disc in that folder's `disks/us`, and runs from the parent working directory
without `--chd`, `--cue` or `--data-root`. A second run uses the `bin/` executable with `--data-root C:\MML1\mml-winpaths1\portable`.
The second folder differs from the configured `/MML1/mml-winpaths1` path; neither game run uses the configured root.
Both use `--play --headless --no-card1 --no-card2 --no-audio --frames 3000 --ramhash build/NAME.hash` and compare the entire hash log
with a Linux run using the same flags and explicit local CHD. The ramhash stop rule ends these title runs before the frame limit.

```text
pc-selftest: PASS (1099 checks; SDL 3.4.16, arena 2097408 bytes)
pc-winpaths: PASS (568 checks; concurrent pwrite, cursor, identity, replacement, junction)
```

The WAV path-rule junction is exercised with `mklink /J`, requiring no admin permission. The runner clears both XDG variables:
HOME set to `C:/MML1/mml-winpaths1/home` gives `.config/mml-pc/config.ini` and `.local/share/mml-pc` below it; HOME cleared gives
`C:/Users/chris/AppData/Roaming/mml-pc/config.ini` and `C:/Users/chris/AppData/Roaming/mml-pc` on the test account.

```text
run_remote: portable ramhash vs Linux: IDENTICAL (--frames 3000)
run_remote: explicit ramhash vs Linux: IDENTICAL (--frames 3000)
run_remote: all passed
```

`pc_winpathstest.exe` checks the full volume/index pair against an independently queried handle, detects replacement by another file,
refuses junction traversal for directories, existing outputs and temporary creation, and compares case aliases as the same output.
Eight threads each issue 128 writes at their own offsets through one descriptor; every output byte and the unchanged shared cursor are
checked. `pwrite` uses a separate `ReOpenFile` handle with `FILE_FLAG_OVERLAPPED`, since an OVERLAPPED passed to a synchronous handle
would still move its cursor ([Microsoft ReOpenFile documentation](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-reopenfile)).

Paths retain the existing narrow CRT interface: names must fit `PATH_MAX` and be representable in the process ANSI code page. UNC,
device and alternate-stream output paths are refused. This is a fail-closed output policy, not a general Windows POSIX emulation;
CRT mode bits and the remaining fork/locking/card limitations in the dependency table are unchanged.
