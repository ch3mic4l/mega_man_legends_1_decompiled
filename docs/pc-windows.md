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
make && make tools                                       # the PS1 build and the SDL3 source; no `make pc` (m7-wincfg1)
tools/pc/win/mingw_install.sh bin/mingw-w64              # once (no root)
make win                                                 # configure_win.py + ninja: build/win/*.exe
make win-check                                           # the same, then one verdict line (cross-compile only, no PC)
make pc && make win-run WIN_DIR='C:\MML1\mml-<task>'     # copy to the PC, the native tests, pc_game's ramhash log vs Linux's
```

`configure_win.py` uses `configure_pc.py`'s source lists and flags, with the differences its docstring lists: MinGW's tools, no
`-fno-pie`, `-D__USE_MINGW_ANSI_STDIO=1 -Wno-format -mcmodel=small`, the Psy-Q `EnterCriticalSection`/`ExitCriticalSection` renamed
(they collide with kernel32's), the Psy-Q `__main` renamed to `PsyQ_main`, `src/pc/win/posix_compat.h` force-included, `src/pc/win/*.c` in place of the card host and the Jev
link, `-static` links with `-mconsole`. The overlays go through `tools/pc/win/ovl_link_win.py` (ovl_link.py with MinGW's ld, objcopy
and nm). The two generators run on the Windows build's own COFF objects (dependency 21, m7-wincfg1): see "Standalone configure" below.

MinGW calls `__main` to run static constructors. The Windows C preprocessor renames the explicit call in `src/main/game.c`
and its empty definition in `libsys.c` together. The compiler-generated startup call still resolves to the CRT. Both builds
of `pc_game.exe` check a constructor counter before processing arguments, so even `--version` fails on zero or repeated calls.

## What builds and what runs

| Program | Builds | Native run on the PC (`run_remote.py --tests --game`) |
|---|---|---|
| `libpcrt.a`, `libgame.a`, `libpcovl.a`, `libpcstubs.a` | yes (all 226 game sources, all overlays) | |
| `pc_selftest.exe` | yes | **PASS (1111 checks)**; abort children and fatal WAV finalization run; two WAV SIGTERM cases explicitly skipped pending dependency 17; WAV junction runs |
| `pc_threadtest.exe` | yes | **PASS (623 checks)**; all four guard/return/timeout child cases run, no skips |
| `pc_gtetest.exe` | yes | **PASS (830 checks)** |
| `pc_datatest.exe` | yes | **PASS (146 checks)** |
| `pc_sputest.exe` | yes | **PASS (8356 checks)** |
| `pc_game.exe` (27 MB) | yes, without the ImGui launcher | **boots to the title headless**: with `--ramhash` the log (6 checkpoints, title window 0x14 at vblank 377) is byte-identical to Linux's; frame dumps at vblanks 300, 1200 and 6000 are byte-identical to Linux's |
| `pc_functest` | Linux-only | decided: Linux-only (user 2026-12-01); C equivalence does not depend on the host platform |
| `pc_gputest.exe`, `pc_gpusoft.exe` | yes | **PASS (384 / 5133 checks)** |
| `pc_xatest.exe`, `pc_xaplay.exe --dummy` | yes | **PASS (286 checks / 10 sectors, 80640 bytes)**; synthetic XA only |
| `pc_padtest.exe`, `pc_padinput.exe` | yes | **PASS (211611 / 61911 checks)**; dummy video, virtual pad |
| `pc_libgtetest.exe`, `pc_sndtest.exe` | yes | **PASS (29975 / 2936 checks)**; fatal and negative-access child controls run |
| `pc_winpathstest.exe` | yes | **PASS (666 checks)**, among them the settings copy that never replaces a file (m7-testbuild20afix1) and the paths 1.0.1 wrote (m7-oldpaths20a); since m7-inierr20a (not in that count) also a new player's first save with a foreign `errno`; included in `--tests` |
| `pc_cdtest.exe`, `pc_videotest.exe` | yes | **FAIL** (13 or 14 of 35370, 14 of 248): filesystem/CUE cases; dependencies 26 and 27 below; assertions retained |
| `pc_cardtest.exe` | yes | **PASS (10193 checks)**, 162 of them the Windows card host's (`win-cardhost`); included in `--tests` since m7-win20a |
| `pc_cdcheck.exe`, `pc_xacheck.exe`, `pc_datacheck.exe` | yes | input-driven diagnostic tools, outside `--tests`; no native correctness claim |
| `pc_santest` | Linux sanitizer build | deliberate ASan/UBSan faults, excluded from the ordinary Windows build |

Native Windows runs use MJS. Configure the developer binaries for the same task folder you pass with `--dir`.
The helper prints the native command, the submit command, and the MJS job ID. It stages the binaries and any
disc with `--input` on a house Windows job. MJS returns the step's output and logs after the game exits.
Each replay milestone reserves one CPU, including when several milestones run concurrently.

## Dependencies on Linux, with their fix or plan

| # | Linux-only dependency | Fix landed in the spike | Plan (M11) |
|---|---|---|---|
| 1 | `long` is 64 bits (`STG_OFF`'s pointer-to-`long` cast; 4,805 errors under LLP64) | `STG_OFF` PC arm: `__builtin_offsetof` (stgrec.h, plwork.h, support.h; PS1 tokens unchanged) | `make pc-check` runs `tools/pc/windows_lint.py`: every single-long cast is audited; callmap host addresses use `PRIxPTR` |
| 2 | ELF section syntax `@nobits` (`ps1ram`, `PRIM_BUF`) | `PC_NOBITS_SECTION` in ps1ptr.h (`"bw"` on PE/COFF); `arena.ld`'s INSERT AFTER works unchanged | none |
| 3 | `ucontext` + `mmap` coroutines | coro.c Windows backend: a hand-written x86-64 context switch (Win64 callee-saved registers, xmm6-15, MXCSR, x87 control word) on a VirtualAlloc'd stack with a guard page; the TEB's stack bounds are swapped with the stack | SEH unwinding across coroutine stacks is not needed today; a crash handler would need it |
| 4 | weak symbols pull archive members (the missing-function stubs) | the stubs are plain definitions on Windows (`PC_MISSING_STUB`) | none while no test overrides one (see 22) |
| 5 | `__start_`/`__stop_` section bounds (missing-function attribution) | placeholders; the attribution check compares nothing on Windows | a linker-script symbol pair or a registry table |
| 6 | `execinfo.h` backtrace | `CaptureStackBackTrace` captures frames; serialized DbgHelp `SymFromAddr` names native frames after the existing game R4 lookup | native `pc_backtracetest.exe`; symbols remain best effort |
| 7 | `fork` (abort, guard-page, WAV signal-end test cases) | wintests1: re-run the exact executable with `CreateProcessW`, bounded wait, captured output and exit/exception checks; Linux keeps fork | implemented; two SIGTERM WAV cases explicitly skip until dependency 17 installs termination finalization; fatal WAV case runs |
| 8 | symbolic links, `lstat`, `O_NOFOLLOW` (output path rules) | output paths refuse reparse components with `GetFileAttributesW`; checked opens use `FILE_FLAG_OPEN_REPARSE_POINT` and compare `GetFinalPathNameByHandleW`; the WAV junction case runs | implemented for output confinement (winpaths1); link creation by the POSIX shim remains unsupported |
| 9 | files are binary | `O_NOFOLLOW`/`O_CLOEXEC` carry `_O_BINARY` (every runtime `open` names one), `binmode.o` for stdio | none |
| 10 | `stat` reflects writes at once; file identity; replacement rename | size via handle; output identity uses full volume serial + 64-bit index from `GetFileInformationByHandle`, including RAM and frame writer temporaries before publication; rename uses `MoveFileEx(REPLACE_EXISTING)` | implemented for output identity (winpaths1); `card_host.c` fstat/fstat checks (417/588/1004 at winpaths1 tip) still use folded CRT metadata; out of scope here, owned by wincard1 / dependency 17 |
| 11 | C11 `fopen` mode `"x"` (player config) | `pc_win_fopen` maps it to `O_CREAT\|O_EXCL` | none |
| 12 | `pwrite`, `getline`, `setenv`, `mkdir(path, mode)`, `fsync`, `fchmod`, `realpath`, `NAME_MAX`, `geteuid` | `pwrite` reopens a separate asynchronous handle and uses `WriteFile` + `OVERLAPPED` offsets; `realpath` preserves the drive and refuses reparse components; other shims as before | offset and cursor controls run natively (winpaths1); modes/ownership retain the spike limitations |
| 13 | `/proc/self/maps` (threadtest's leak check) | `pc_win_mapped_bytes`: a VirtualQuery walk | none |
| 14 | glibc printf (`%zu`, `%p` with `0x`) | `-D__USE_MINGW_ANSI_STDIO=1`; `ps1_from_host` prints `%#llx` | `-Wno-format` hides format checks on Windows only: keep the Linux build's checks as the gate. **Confirmed (m7-wincfg1, 2026-12-01):** `build/pc/build.ninja` has no `-Wno-format` and 1,275 compile edges with `-Wall -Wextra -Werror` (`-Wall` enables `-Wformat`; a `%d` given a `long` fails the Linux build with `-Werror=format=`) |
| 15 | Psy-Q names clash with Win32 (`EnterCriticalSection`, `ExitCriticalSection`; `OpenEvent` in a TU that includes `windows.h`) | `-D` renames on Windows; no Psy-Q-facing TU includes `windows.h` | `make pc-check` runs the `windows-header` lint; coroutine stack mapping goes through `src/pc/win/stack_map_win.c` |
| 16 | the medium code model's `.refptr` stubs break the overlay merge | `-mcmodel=small` | none |
| 17 | memory card host (flock, signals) | `card_host_win.c`: `LockFileEx` sidecar, `FlushFileBuffers`, same-directory `MoveFileEx(REPLACE_EXISTING\|WRITE_THROUGH)`; native `pc_cardtest` | file-backed cards and save/Continue parity; see Windows memory cards below; output-alias confinement still depends on rows 8/10 |
| 18 | the Jev link (FIFOs, `poll`) | `jev_link_win.c` refuses `--jev-live` | named pipes, or leave Linux-only (a developer tool) |
| 19 | player paths from `HOME`/XDG | absolute XDG then HOME as before; with HOME absent, `SHGetKnownFolderPath(FOLDERID_RoamingAppData)` supplies `mml-pc/config-2.0.ini` (1.0: `config.ini`, copied once) and the data directory | native HOME-set and HOME-cleared runs recorded below (winpaths1) |
| 20 | `PC_REPO_ROOT` is a compile-time absolute Linux path | Windows game data root is the executable directory, overridden by `--data-root DIR`; bundled `disks/us` takes priority over the saved disc default; Linux developer builds keep `PC_REPO_ROOT`. Release builds take none (RP-Q2 (b), m7-relpath1 / m7-relpath1fix1): `build/pc/release/pc_game` finds its folder with `SDL_GetBasePath`, `build/win/release/pc_game.exe` (`-DPC_RELEASE`, `--strip-debug`) through `pc_win_data_root`, a drive-letter root that `pc_out_confine_dir` accepts | native relocated and explicit-root title hashes compared with Linux (winpaths1); `pc_winpathstest` drive-letter root controls (574 checks) and the release exe's own-folder title run, ramhash and frame dump IDENTICAL to Linux (`run_remote.py --release`, relpath1fix1); `tools/pc/dist.py --check-exe` clean on the release exe |
| 21 | the generators `gen_syms.py` and `closure.py` read ELF | **done (m7-wincfg1):** `gen_syms.py --nm` and `closure.py --binutils --libc mingw --rename` read the COFF objects through MinGW's nm/objdump; the Windows build configures and builds alone, its generated files byte-identical to Linux's | none |
| 22 | `pc_functest`: objcopy `--weaken-symbol`, `--add-symbol` aliases, `ld --wrap` | not built | decided: Linux-only (user 2026-12-01); tests C equivalence against original behaviour, independent of the host platform |
| 23 | the ImGui launcher (`-DPC_GAME_LAUNCHER`) | **done (m7-winwindow1):** Dear ImGui's core and SDL3 backends from the pinned `tools/imgui` are compiled by MinGW's g++ in `build/win/build.ninja` (no CMake), `pc_game.exe` links with g++ `-static` (system DLLs only) and `LICENSE.imgui.txt` is copied beside it; `launcher.cpp` takes paths as UTF-8 through `utf8()` (`path::c_str()` is `wchar_t *` on Windows). The launcher window shows in the user's session | non-ASCII paths in the config's disc field (`fs::path(char *)` reads the ANSI code page on Windows): with the data-root task |
| 24 | dummy video/audio only tested | **done (m7-winwindow1), the pad and the listening are the user's check:** windowed in the user's session through an interactive scheduled task (`tools/pc/win/win_window.py`): video `windows`, renderer `direct3d11`, audio `wasapi` (0 underruns), frame dumps byte-identical to Linux's; `_WIN32`-only log lines name the audio driver/device and every joystick and gamepad SDL sees (no pad was plugged in: `joysticks=0`) | the user's first look (`first_look.bat`, below) |
| 25 | `ld` warns "stripping non-representable symbol" (absolute `syms.ld` symbols in a PE image) | harmless (symbols are resolved; only the symbol table drops them) | none |
| 26 | CD test filesystem assumptions and drive-absolute CUE FILE paths | wintests1 builds and runs `pc_cdtest`; failing assertions retained | port test link/mode controls to native equivalents (dependencies 8/12); audit drive-rooted CUE paths and RAM-hash output cases; see measured cases below |
| 27 | video test filesystem controls and frame-target publication | wintests1 builds and runs `pc_videotest`; failing assertions retained | native hard-link/symlink creation controls (dependency 8); repeated frame-target publication repaired by winpaths1fix1; see measured cases below |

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
| 1 | Make the Windows configure standalone: read symbols with `nm` in gen_syms.py/closure.py (dependency 21); a `make win` target and a `make win-check` that only cross-compiles | M (1 day); **done (m7-wincfg1, 2026-12-01)**: `make win`, `make win-check`, `make win-run`, the farm's `win-check` (see "Standalone configure") |
| 2 | Run `pc_game.exe` windowed on the PC: SDL video, WASAPI audio, a pad; the user's first look (dependency 24) | S (half a day + user check). **Done (m7-winwindow1)** but the user check: "Your first look on Windows" |
| 3 | The ImGui launcher in the Windows build (dependency 23) | S. **Done (m7-winwindow1)** |
| 4 | Windows card host and native `pc_cardtest` implemented (dependency 17); `card_run.py` validates the release card-attack New Game/save/Continue leg against Linux | implemented; validation in the wincard1 report |
| 5 | Data root and player paths (dependencies 19, 20): implemented by winpaths1; native portable and explicit roots, HOME and AppData checked below | S |
| 6 | Output reparse refusal, full file identity, and offset writes (dependencies 8, 10, 12): implemented by winpaths1; WAV junction and synthetic native controls below | S |
| 7 | wintests1 implemented: child processes and remaining tests built/run; cardtest belongs to wincard1; SIGTERM WAV needs 17; CD/video failures carried as 26/27 | implemented, follow-ups named |
| 8 | Release replay on Windows via `tools/pc/win/release_replay.py` ([commands](commands.md)). Compares complete RAM-hash files against Linux at the same revision. Linux checks Jev facts. Windows checks presses, windows, frame/save endpoints and its own card chain | At `8f88f01f71` (m7-winreplay1 r2) 300 of the 373 milestones ran on Windows: 1 PASS (`boot-title`, byte for byte), 299 DIFFER, each first at CD finish 8 (vblank 513, 517, 6663 or 6667) on RAM page 159, hash lines 9-10; 73 not run (MJS GAP (Windows) at the time). Linux passed 372/373 together and passed `long-play` separately on MJS. m7-winparity1 (merged in `e156d95d2c`) found the writer: host stack residue in the pose matrix copied to the actor slot (bytes `0x8009F27A-0x8009F287`, below); the native yaw and YXZ builders now initialise it. A Windows rerun after that fix has not been made, so full cross-platform parity remains open. |
| 9 | `pc_functest`: decided: Linux-only (dependency 22, user 2026-12-01) | decided |
| 10 | Backtraces and Windows portability audit (m7-winpack1); shared release zip packager and portable launcher/data-root integration (m7-winpack2) | implemented; graphical click-through remains with user |

At CD finish 8 the title sprite occupies the first class-0x20 actor slot. Its
pose builder copies a 32-byte matrix to slot offset `0x160`. The rotation
routine writes 18 bytes, leaving two padding bytes and three translation words
from the host stack. The native yaw and YXZ builders now initialize their local
matrix before computing the rotation. This covers bytes `0x8009F27A–0x8009F287`
across both differing hash lines. The six-milestone Windows comparison remains open.

## Standalone configure (m7-wincfg1, 2026-12-01)

The Windows build no longer needs a Linux PC build. `configure_win.py` gives `build/win/build.ninja` the two generator edges itself:

- `gen_syms.py --nm <MinGW>/x86_64-w64-mingw32-nm` writes `build/win/syms.ld`. Only the PC objects' defined names come through nm
  (`nm -f sysv`); the PS1 ELFs are read as before.
- `closure.py --binutils <MinGW>/x86_64-w64-mingw32- --libc mingw --rename EnterCriticalSection=PsyQ_EnterCriticalSection --rename
  ExitCriticalSection=PsyQ_ExitCriticalSection --rename __main=PsyQ_main` writes `build/win/closure/`. Symbols come through `nm -f sysv`; sections and
  relocations through `objdump -h`/`-r`, keyed by section name. Two sections with one name in an object are an error. A local label
  that `ld -r` kept from several sources (an overlay's `.LC0`s) reaches every section it names: only constant sections, so the
  walk's result stays the same. `--libc mingw` classifies library references against MinGW-w64's static libraries
  (`closure.MINGW_LIBS`). `--rename` undoes the build's `-D` renames (dependency 15), so the generated C names the Psy-Q functions
  as Linux's does and the same `-D` compiles it.

Proof, all on the same sources:

| Output | Linux build, before (ELF reader) | Linux build, after | Host binutils on Linux's objects | Windows build (MinGW binutils, COFF) |
|---|---|---|---|---|
| `syms.ld` | reference | identical | identical | identical |
| `closure/stubs.c`, `r4_main.c`, `r4_ovl.c` | reference | identical | identical | identical |
| `closure/closure.json` | reference | identical | identical | differs in platform facts only: libpcrt names 613 → 625, walked sections 1,250 → 1,183 (main) and 9,422 → 8,922 (overlays), libc names (glibc's `__stack_chk_fail`, `__stpcpy_chk`, `__strcpy_chk` against MinGW's `strcat`, `strcpy`) |
| `build/pc/build.ninja` | reference | identical | | |

The Linux build keeps its ELF reader (no change to `build/pc/build.ninja`). The binutils reader is checked against the ELF reader
by `tests/test_gen_syms.py` and `tests/test_closure.py`, which also compile the closure's synthetic sources for Windows and compare
when MinGW is installed. `tests/test_configure_win.py` checks the ninja file needs nothing from `build/pc`.

- **Make targets:** `make win` (`tools/pc/win/win_check.sh --build`), `make win-check` (then every program of `all` checked to be a
  PE x86-64 image, one `win-check: PASS|FAIL` line), `make win-run` (`run_remote.py --no-build --tests --game`). `WIN_DIR` is the
  folder on the PC and also sets the programs' `PC_REPO_ROOT` (`C:\MML1\mml-x` → `C:/MML1/mml-x`, the drive kept: m7-win20a). The default folder is
  `C:\MML1\mml` (`run_remote.py`; winspike1's `C:\mml` moved there on 2026-12-01). Each task uses its own `C:\MML1\mml-<task>`.
- **Native Windows tests and game comparison.** After building at the committed revision, run
  `.venv/bin/python tools/pc/win/run_remote.py --no-build --tests --game --dir 'C:\MML1\mml-<task>'`.
  The game comparison also requires the matching Linux `build/pc/pc_game`. The legacy `--farm` flag exits 2.

Runs (2026-12-01, commit `79eca0d705`):

| Run | Result |
|---|---|
| a fresh worktree (`tools/ci_local.sh --rev 79eca0d705 --keep --steps win-check`: setup, tools, extract, `make`, `make check`, hygiene; never `make pc`), its `build/win` deleted, then `MML_MINGW=<this tree>/bin/mingw-w64 make win-check` | `win-check: PASS (6 programs: ...)` in 62 s at -j16 (367 steps, the deps included); still no `build/pc`; its `syms.ld`, `stubs.c`, `r4_main.c`, `r4_ovl.c` identical to the Linux build's |
| the same ci_local run's `win-check` step, `pc_farm_build.py --win-check --local-in-window` | `pc-farm-build: PASS (win-check: 79eca0d7051e: job 4h7osy3o on newfarm, -c 8 after a fallback from -c 16 (job 4h142mnq cancelled), 6 programs, build 342 s wall, peak 2092 MB, fetched 12.0 MB)`; the step took 52 min, almost all of it queued |
| `make win-run WIN_DIR='C:\MML1\mml-wincfg1'` (on the Windows PC) | the five tests PASS (selftest 1095, threadtest 619, gtetest 830, datatest 146, sputest 8356 checks); `pc_game.exe` 3000 frames headless: ramhash logs (6 checkpoints) IDENTICAL to Linux's |

## Windows memory cards (m7-wincard1)

`src/pc/win/card_host_win.c` implements the existing card-host API without Psy-Q
headers. Its Win32 critical-section calls explicitly undo the game's compile-time
`EnterCriticalSection` rename. Windows-only sources and the native host-test harness
are selected by `configure_win.py`; Linux still uses `card_host.c` and `host_test.c`.
The image-core and BIOS-model tests are shared unchanged.

A nonblocking exclusive `LockFileEx` lock covers byte zero of `<card>.lock` for the
whole session, including image replacements. Read-only planning never creates a
sidecar, directory or card. Commit pins any missing directories, takes all locks,
then rechecks both images before creating either missing card. Existing images
must be plain 131072-byte files; writable hardlinks and reparse points are refused.
Existing parent paths are canonicalized through `GetFinalPathNameByHandleA`.
Directory handles omit delete sharing and remain open through the session, so
an ancestor cannot be renamed or replaced by a junction after validation. Paths
use ordinary local drives: UNC/device/ADS paths, DOS devices, short-name `~` aliases,
and trailing dots/spaces are refused. Blank/file-backed scratch cards never write.
The default card is `%LOCALAPPDATA%/mml-port/cards/card1.mcd`; explicit paths work
when that variable is unavailable.

A start that fails (m7-winpack20a) tells the player what to do: allow the folder, choose a card
whose folders are not links, or close the other copy. The path of the
game's folder may have 229 characters; a longer one is refused with the advice to move the folder
to a shorter place. After a double click the console window
belongs to the program alone and would close with it, so `pc_win_hold_console`
(`src/pc/win/start_error_win.c`) keeps it open until Enter. From a prompt or a script nothing waits.

Each changed BIOS call writes an exclusively created same-directory `.tmp`, flushes
its handle with `FlushFileBuffers`, closes it, then publishes with
`MoveFileExA(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`. Initial creation
omits replacement so an intervening file is refused. `MOVEFILE_COPY_ALLOWED` is
absent: no fallback can copy half an image to a different volume. This also supports
the initial creation case that `ReplaceFile` does not. Windows has no corresponding
supported user directory-handle fsync; write-through move is the Windows durability
request, not a claim about power-loss guarantees of every disk/controller. Failed
publication preserves the old card and retries the dirty image at the next call
and exit. Stale temporary hardlinks are unlinked, never truncated.
Replacement does not preserve the old card's attributes or ACL: the temporary
has normal attributes and inherits the directory ACL. This is acceptable for
user-owned saves in a user-chosen directory; directory permissions govern the
replacement, so custom per-file permissions should be set at directory level.
See Microsoft's [LockFileEx](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-lockfileex),
[FlushFileBuffers](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-flushfilebuffers)
and [MoveFileExA](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-movefileexa) contracts.

The exit finalizer and deliberate missing-call abort finalizer flush dirty cards.
Synthetic CRT SIGINT/SIGTERM handlers only record a pending signal and reinstall themselves;
the next completed card call or explicit flush saves and exits in normal control
flow. Ignored CRT dispositions remain ignored. SIGTERM is not generated by Windows
(it can be raised explicitly), and Windows Ctrl events use the native handler
instead. See Microsoft's [CRT signal restrictions](https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/signal).
No file I/O or mutex acquisition runs inside the CRT signal handler. A console-control handler, registered after the CRT handlers, handles Ctrl+C,
Ctrl+Break, close/logoff/shutdown on its OS thread, waiting for the same recursive
mutex before finalizing and exiting even outside a card call. An inherited
SIGINT ignore disposition keeps Ctrl+C ignored; Ctrl+Break still saves and exits.
Windows has no SIGHUP. Forced process termination has no
finalizer (as with kill -9); native tests terminate a child at six numbered hooks
covering five distinct publication states (step 5 coincides with step 4; no directory
fsync) and check old-or-new bytes. The 36 Linux hard-linked-temporary kill trials
have no Windows counterpart: Windows checks one stale-hard-link unlink only.
Windows can forcibly end a console-close
handler after its OS timeout, so this is a best effort shutdown flush.

Reproduce on the assigned PC, confined to `C:\MML1\mml-wincard1`:

```sh
.venv/bin/python tools/pc/win/configure_win.py --repo-root /MML1/mml-wincard1
nice ninja -f build/win/build.ninja -j16
.venv/bin/python tools/pc/win/card_run.py --dir 'C:\MML1\mml-wincard1' --tests
.venv/bin/python tools/pc/win/card_run.py --dir 'C:\MML1\mml-wincard1' --route
```

The route uses `config/pc_play_attack.press`, `--save-at pass:87281 0`, then exits
and reopens that card with `config/pc_play_attack_card.press` through pass 6000.
There are no save-stage/entry/position overrides. The script compares all 131072
bytes with Linux and prints both SHA256s; Continue must reach stage 5 and leave
both images unchanged. Its logs/images remain ignored under `build/wincard1`.
Reruns require removing only this task's previous `wincard1-parity.mcd` and sidecar
on both machines; generated cards are deliberately never overwritten.

The merged m7-winpaths1 work supplies common output confinement, case-insensitive
reserved-name comparisons and full volume/index identity for output aliases
(rows 8/10). The card host separately checks full 64-bit file indexes and
case-insensitive reserved names between slots. These checks cover the implemented
paths; they do not establish safety for every possible Windows output alias.
Native host tests cover file size,
read-only images, junction refusal, hardlinks, locked second openers, scratch,
write failure/retry, interruption boundaries and deferred/ignored CRT signals.

A build blocker inherited after the spike is handled only in the Windows
configuration: `memcard_save.c`'s offset assertion casts the constant offset to
`long` (32 bits on Windows). Its pointer-cast warning remains visible but is
nonfatal for that one source; the assertion still compiles. PS1 and Linux flags,
sources and generated Linux ninja file are unchanged.

Native measurement: `pc-cardtest: PASS (10139 checks: 2626 image core, 7405 operation model and HLE, 108 host side)`.
The unmodified card-attack save route produced 131072 bytes on each platform,
SHA256 `4753df3500b16206428f20642b49dcedbfe641ad19f70754b79e51d0f8482187`;
Continue reached stage 5 on both and preserved the image. These are measured card
bytes, not a claim that all runtime state or all routes are identical. The task
report binds the final rerun to its tested commit. Native console-close/logoff
injection was not exercised; the native signal controls exercise CRT raise only.

## An app's own folder (m7-xboxsave20a)

A program that is installed as an app runs in an app container, on a console always. There (measured on the console,
2026-12-26) every folder above the app's own answers "access denied", `Q:\` too; no form of a real name that holds a drive
or a volume id is told (error 5), but the name on the volume (`FileNameInfo`), the volume's serial number, the attributes
and the file number are. The rule, only when `pc_win_app_container()` says 1:

- A parent that answers "access denied" is passed over. Everything readable is checked, and pinned against renaming, as in an
  ordinary program, so from below the last closed folder down nothing is left out. The folder a file or folder is made in must
  be readable.
- Since a closed folder cannot be pinned, each card file that is opened by its path (`.mcd`, `.lock`, a 1.0 card's lock) must lie, once
  open, in the pinned folder by volume serial number and real name; the folder is compared again before a missing folder is made in it and before the locks are taken.
- **A save never looks a name up from the top** (m7-xboxsave20afix1). The old `.tmp`, the new one and the card are names in the pinned
  folder's own handle (`NtCreateFile`), and the file that is renamed over the card is the open one that was written
  (`NtSetInformationFile`), so no other folder's file can be replaced or deleted, whatever the path leads to meanwhile. Win32's own rename looks its
  target up again and cannot promise that. If the system does not offer these calls, or the card's path leads to another folder just
  before the rename, nothing is replaced, the card stays marked as not saved, the game says so and tries again at the next call and at exit.
  An ordinary program keeps `MoveFileExA`: there every folder of the path is pinned.
- **One card, two names.** Cards that exist are compared by volume serial number and file number, as ever. A card that is
  not made yet is compared by volume serial number, the real name of its folder on the volume, and its own name. The lock
  between two programs is on the `.lock` file itself, so it does not depend on the spelling. No drive name is used.
- **Not checked any more, in an app only:** whether a closed parent is itself a link, and what the drive letter stands for.

The settings (`mml-pc/config-2.0.ini`) and the cards (`mml-pc/card1.mcd`) lie in the one folder the app's front names with
`pc_win_set_app_folder(path)` before the settings are read; without it they are refused, never put elsewhere. That folder must be
the app's **LocalState**: Microsoft says of it that it "is backed up to the cloud"
([LocalFolder](https://learn.microsoft.com/en-us/uwp/api/windows.storage.applicationdata.localfolder)) and that "Local app
data reliably persists through app updates"
([Store and retrieve app data](https://learn.microsoft.com/en-us/windows/apps/develop/data/store-and-retrieve-app-data)).
In an app `LOCALAPPDATA` names another folder (`AC`), which those pages do not mention, so it is never used there. Uninstalling the
app deletes LocalState with the saves in it. An ordinary program cannot name such a folder (the call is refused).

`tools/pc/win/run_remote.py --app` runs this on the Windows PC without installing anything: `pc_applaunch.exe`
(`src/pc/win/app_launch_test_win.c`) starts `pc_cardtest.exe` in an app container, with closed parents and a drive `Q:` only it sees:
the whole card suite, then single starts (settings and a save written, read by the next start, two starts at once, the
program ended at each step of a card write and in the middle of saving settings). Every start that opens the cards compares both whole
cards, all 131072 bytes, with images the test builds itself. Settings are interrupted only after that start has completed a
save; the file must then equal one of the two complete versions kept by an undisturbed start. The verdict also needs the exit code of every start, the
start that holds the card included, and the number of host checks. The laptop still tells real names with a
drive where the console does not; the code asks for none.

**Not tried on a real machine:** a full disk and a power cut. What is shown is a program that ends, or is ended, at any step of a save.

## Backtraces and LLP64 source audit (m7-winpack1)

The Windows `execinfo.h` exposes the existing `backtrace` API without including
Win32 headers in its callers. `backtrace_win.c` uses
[CaptureStackBackTrace](https://learn.microsoft.com/en-us/windows/win32/debug/capturestackbacktrace)
and [SymFromAddr](https://learn.microsoft.com/en-us/windows/win32/api/dbghelp/nf-dbghelp-symfromaddr).
All DbgHelp initialization and lookup calls share an SRW lock, as required by
Microsoft's single-threaded DbgHelp contract. Lookup uses the current process
and an empty search path; it requests no symbol server. A missing symbol leaves
the raw address available. The missing-function diagnostic first uses its game
R4 table, then tries DbgHelp for native frames. The synthetic exported caller in
`pc_backtracetest.exe` proves capture and an actual name lookup without a disc.
The Windows build links `dbghelp` (the Windows system DLL).
Unwinding across the hand-written coroutine switch still has the limitation
recorded in dependency 3; this does not claim SEH coverage across stacks.

`make pc-check` runs both checks in `tools/pc/windows_lint.py` over `src/` and
`include/`. Direct `windows.h` includes belong only in `src/pc/win`. Each cast to
single `long` or `unsigned long`, including a local typedef of those types,
requires an exact reviewed line, occurrence count and reason in the script.
The audit includes inactive PS1 branches. Existing null-record offset assertions
are bounded constant offsets, not live pointer conversions; their inherited
Windows compiler warning is retained. Scalar sizes, indices and PS1 offsets are
explicitly reviewed. New or changed casts fail until reviewed; host addresses
must use `intptr_t`/`uintptr_t`, and address formatting uses `PRIxPTR`.
This is a conservative textual audit, not type inference: implicit conversions
and typedef chains across headers still require compiler and reviewer checks.
The separate Linux GPU test's `long far`/`k << 32` remains test-portability debt
for the Windows test work; its audited cast is only an arena-relative offset.
Synthetic regression controls live in `tests/test_windows_lint.py`.


## Runtime paths and output checks (m7-winpaths1 r1)

The Windows game finds `disks/us/MML.cue` or `disks/us/MEGAMAN_LEGENDS.chd` beside its executable. `--data-root DIR` overrides that
root before input and output options are resolved; output files still belong under its existing `build/` directory. Explicit `--cue` or
`--chd` keeps priority. Linux's compile-time root and HOME/XDG defaults are unchanged. Absolute XDG paths still take priority on Windows;
with no HOME, config and player data use the roaming AppData `mml-pc` directory. The root and config name are printed at startup.

Windows currently requires the data root and all its ancestors to be free of junctions, symlinks and other reparse points, and
requires long path spellings rather than 8.3 short aliases (including `MML_TMPDIR`). For a portable folder, copy it to an ordinary
local directory with those properties and create `build/` there before running. Unlike Linux, which resolves links above the root,
Windows rejects them too; it also refuses junctions below `build/`. This documented restriction is the winpaths1fix1 fallback;
resolving root handles through ancestor junctions remains future work.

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
with a Linux run using the same flags (since 2026-12-24 also 1.0's options, `tools/pc/original.py`) and explicit local CHD. The ramhash stop rule ends these title runs before the frame limit.
The first start has no `HOME`, as a player's has none; since 2026-12-30 it gets a person's folder of its own (`person\` in the task folder, by
`USERPROFILE`, `APPDATA` and `LOCALAPPDATA`), and each start has to name its settings file there (`pc_game: player config:`).

```text
pc-selftest: PASS (1111 checks; SDL 3.4.16, arena 2097408 bytes)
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

Paths retain the existing narrow CRT interface: names must fit `PATH_MAX` in UTF-8 bytes. The process code page is UTF-8
(`src/pc/win/utf8.manifest` in `pc_game.rc`, Windows 10 1903 and later; m7-win20a), so any letters work; an older Windows ignores the
manifest and takes only names in its own code page.
Settings files of 1.0 and 1.0.1 hold paths in the PC's old code page (m7-rel102fix1; `src/pc/game/old_path.h`). A path with other than
plain letters is read in that page first: if the file exists, it is the one 1.0.1 used. Otherwise valid UTF-8 stays, and other bytes take
the old page's name. If neither can be told (the drive is missing), the game does not start with that card and leaves its line alone. A
saved path gets the line `# mml-pc: UTF-8 path` above it and is not decided again; a file with only plain letters keeps its bytes.
2.0 decides when it first copies `config.ini` (`settings_import.c`, m7-oldpaths20a), so `config-2.0.ini` starts with marked paths; a copy
made before that is decided at each read. A path that is good in both readings and has no file under either stays unmarked. A card path
with other than plain letters, marked or not, needs its 1.0 card or its 2.0 card there: otherwise the start is refused and no card is
made.
The save keeps the reason of a failed open before it calls anything else (m7-inierr20a). `pc_old_page()` goes into Windows' own
libraries, and system code may leave any `errno` behind: read after it, a missing settings file was reported as "cannot open config
...: No error" and a new player could not start. `pc_winpathstest` puts such an `errno` behind the real `pc_old_page()` (`--wrap`),
`pc_launcher_demo --test` does it for the launcher's first Start, and `tests/test_pc_user.py` behind the library calls of the save.
A disc or card path with a drive and no folder keeps its text (`pc_user_path_no_folder`), so the launcher can show it for repair; it is
never opened. UNC,
device and alternate-stream output paths are refused. This is a fail-closed output policy, not a general Windows POSIX emulation;
CRT mode bits and the remaining fork/locking/card limitations in the dependency table are unchanged.


Fix-round native verification (m7-winpaths1fix1 r1, 2026-12-01), configured with
`tools/pc/win/configure_win.py --repo-root C:/MML1/mml-winpaths1fix1` and run in that task's separate folder:
`cd /d C:\MML1\mml-winpaths1fix1 && set MML_TMPDIR=C:\MML1\mml-winpaths1fix1\build&& bin\pc_videotest.exe`.
The normal failures-only reporter completed all 236 checks: assertions `566`, `359` (both loop orders), and `412` had no failure.
The remaining 14 failures are link/symlink creation and their dependent assertions (408–410, 420, 594, 598, 600 twice, 607, 610,
619, 620 twice, 621); dependency 27 carries only those cases. The earlier frame-publication carry was a winpaths1 identity regression,
now fixed, rather than a test-portability limitation. Selftest passed 1111 checks, threadtest 623, sndtest 2936, gpusoft 5133,
and padtest 211611. Selftest and threadtest also passed from `bin/` with `MML_TMPDIR` set to the task's build directory.


## Native test coverage (m7-wintests1 r1)

Configure the compile-time test root for the target PC, preserving the drive prefix:

```sh
.venv/bin/python tools/pc/win/configure_win.py --repo-root C:/MML1/mml-wintests1
ninja -f build/win/build.ninja
.venv/bin/python tools/pc/win/run_remote.py --no-build --tests --dir 'C:\MML1\mml-wintests1'
```

`--tests` runs eighteen programs, including the memory cards' `pc_cardtest` (m7-win20a), the existing path controls, the dummy XA player and winpack1's `pc_backtracetest`. It clears inherited SDL video/audio
choices so selftest can exercise its driver fallback; each SDL test selects its own dummy driver. It prints each program's own
summary, so expected failures from sndtest's negative census controls cannot masquerade as the test verdict. The child runner uses
an exact executable path, a bounded wait, a delete-on-close capture under `build/`, and explicit abort/access-violation status checks.
The pad test uses a Windows watchdog thread in place of `alarm`; GPU capture uses a binary temporary stream in place of open_memstream.
Linux keeps its fork and alarm paths, and its build manifest generator is unchanged. No Windows header enters a Psy-Q-facing TU.

Two WAV SIGTERM cases are named skips (dependency 17's Windows card host has no termination handler); the abort and fatal WAV child
cases run. `pc_threadtest` has no skips. The following failures remain measured attempts, not passes:

- Dependency 26: `pc_cdtest` rejects a drive-absolute CUE FILE (`cdtest.c:517`); EXE/RAM-hash cases require real symlink/hard-link
  creation and link metadata (`exetest.c:661-693,761-767`), host-mode denial (`736-742`) and an output-open investigation (`718`).
  The POSIX shim deliberately refuses link creation and does not implement POSIX directory permissions. Repeated runs may also
  encounter a directory left by the permission control (`734`: 13 failures in a fresh folder, 14 in a used one; m7-win20a).
- Dependency 27: `pc_videotest` hard-link preservation/refusal (`444-446,643-657`) and symbolic-link controls (`456,630-636`)
  still fail because POSIX link creation is unsupported (line numbers and count, 14 of 248, at m7-win20a). Frame-target publication checks (`566,359,412`) pass after winpaths1fix1;
  the measured correction is recorded above. Dummy SDL rendering and input checks execute in that run.

`pc_functest` is an authorized Linux-only exclusion; `pc_santest` is the deliberate-fault Linux sanitizer control. The three diagnostic
executables build but need explicit input-driven invocations; they are not automated test programs.

## A real window on the PC (m7-winwindow1, 2026-12-01)

The game and launcher use native MJS jobs with `--desktop`. A logged-on user is required.
The launcher probe enumerates windows for its own child PID and stops that child after inspection.

Measured on 2026-12-01 (`win_window.py --no-build --dir C:\MML1\mml-winwindow1`, i5-1135G7, the user logged on at the console):

| Check | Result |
|---|---|
| window run, 1300 frames, default SDL drivers | exit 0; `pc_game: video=windows renderer=direct3d11 startup=default`; `pc_game: audio=wasapi device=Speakers (2- Realtek(R) Audio)`; audio `underruns 0, stalls 0` |
| frame dumps at vblanks 300 and 1200 (window) vs `build/pc/pc_game --play --headless ... --dump-frame` | **IDENTICAL** byte for byte, both |
| pad | `pc_game: joysticks=0` (none plugged in); a pad prints `joystick ID "name" gamepad=1` and `gamepad ID "name" opened=1` (also when plugged in later) |
| launcher (`--launcher`) | `window title="Mega Man Legends" class=SDL_app size=816x699 visible=True` in session 1; stopped by the script |

Output files (`--ramhash`, `--dump-frame`, `--dump-at`, `--save-card`) must lie under `build\` of the data root: the folder of `pc_game.exe`,
or `--data-root`. The tools stage the program in `bin\` (`vk_run.ps1`: in a folder of its own) and fetch from the task folder's `build\`, so
they pass `--data-root` with the task folder. The player config goes to `%HOME%\.config\mml-pc`; the runs set `HOME` to the folder's `home\`.

`win_window.py` compares each picture with one of the Linux `build/pc/pc_game`, which must be built in the same checkout: a developer build
refuses output paths outside its own. A side without a picture is `MISSING on Windows` or `MISSING on Linux`, with the Linux program's own
error line below; `DIFFER` means that both pictures are there. Both are failures.

## Your first look on Windows

Ready in `C:\MML1\mml-winwindow1` on the Windows PC (written by `win_window.py`, from `tools/pc/win/first_look.bat`):

1. Double-click **`first_look.bat`** in that folder. A console window opens (it stays while the game runs), then the **launcher**
   ("Mega Man Legends", with the banner). The disc field already names `disks\MEGAMAN_LEGENDS.chd`. Press **Start**.
2. Check the **window**: the picture fills it, it can be resized and moved; **F11** toggles fullscreen and back.
3. **Sound**: music and effects play through your default output device (SDL's WASAPI driver).
4. **New Game**: start one and play a minute (keyboard: W A S D move, Space, left Shift, F, E = Cross Circle Square Triangle, the mouse aims, Enter = Start).
5. **Pad**: plug in an XInput controller (an Xbox pad or one in XInput mode) before or during the game; it should move Mega Man.
   `first_look.log` lists it (`pc_game: joystick ... gamepad=1`, `pc_game: gamepad ... opened=1`).
6. **Save + Continue: not part of this look**: memory cards are off (`--no-card1 --no-card2`) until the Windows card host is on master
   (dependency 17).
7. **Clean exit**: Choose Quit game and confirm Yes, or use the window's close button; the console window closes. `first_look.log` beside the `.bat` holds the
   game's messages and its exit code (`pc_game exit code 0`); send it along with anything that looked wrong.

`C:\MML1\mml-winwindow1` (the disc and the programs) stays on the PC until you report this look done; then the orchestrator's cleanup task deletes it (or you may delete it yourself). Orchestrator ruling WW1-R1, 2026-12-01.


## Windows release zip (m7-winpack2)

`make dist-windows DIST_VERSION=2.0-test2` builds the launcher with the standalone
MinGW configuration and writes `build/dist/mml-pc-2.0-test2-windows-x86_64.zip`.
Run `make pc-vk-sdk` and `make pc-fsr-sdk FSR_TARGET=windows` first. The target sets `MML_VK=1 MML_FSR=1` through the build and relink, even after a plain `make win`, which still needs neither kit. Both packaging and `dist.py --check` require the marks of the Vulkan renderer and of FSR 2.3 and 3.1 in the 2.x executable; without the FSR kit the build stops and names the command. The program lists its renderers on `--version`.
It ships the release program `build/win/release/pc_game.exe` (`-DPC_RELEASE`,
no `PC_REPO_ROOT`, m7-relpath1fix1), not the developer `build/win/pc_game.exe`,
and like `dist-linux` refuses an exe or zip member holding a build path (the
checkout root or the builder's home, as UTF-8 or UTF-16LE; m7-winproof1).
Like `dist-linux`, it replays the link into a map, requires a byte-identical
executable and generates notices from the archives actually linked, including
MinGW-w64 CRT/winpthreads and GCC runtime terms. All runtimes are statically
linked; Windows system DLLs remain operating-system dependencies. The shared
allow-list check refuses a stray file, duplicate, symlink, oversized member,
invalid executable or non-text notice. Synthetic controls live beside Linux's
in `tests/test_pc_dist.py`.

The same commit, version and toolchain give the same zip, byte for byte: the release link writes no link time
into the PE header (`--no-insert-timestamp`, m7-winrepro1). Another MinGW version may give other bytes.

The zip contains one folder with exactly `Mega Man Legends.exe` (the release
`pc_game.exe` under the player's name; the build output keeps its name, which the
tools and tests use; m7-rel10name1), `THIRD_PARTY_NOTICES.txt`, `LICENSE` and
`README-FIRST.txt`. Both `pc_game.exe` programs carry an icon resource, so Explorer,
the desktop and the taskbar show white MML on blue: `tools/pc/win/app_ico.c`, built
and run with the host gcc, writes `build/win/gen/pc_game.ico` (16, 32, 48 and 256
pixels; 16 is the 32 drawing halved) from the window icon's drawing
(`pc_app_icon_pixels`, `src/pc/sdl/app_identity.c`), and MinGW's `windres` compiles
`src/pc/win/pc_game.rc` with it into `build/win/obj/gen/pc_game_rc.o`. The icon file
and the resource hold no date or path. Expand it into a writable folder. Put the
user-owned CHD in `disks/us/MEGAMAN_LEGENDS.chd` beside the executable (or select
a CHD/CUE with the launcher); the default data root is the executable's folder.
The embedded Windows README explains first run, player settings/cards and
`--data-root`. The archive contains no disc, BIOS, disc tools or build tree.
GitHub releases and the user's graphical click-through are separate steps.

The carried SIGBREAK regression now includes a record-only callback installed
before `pc_cardhost_install()` and a second variant installed afterward. The
before-install variant initialises the CRT early and therefore also passes the
old registration order. The after-install variant preserves lazy CRT registration
inside install: a scratch old-order binary on the native PC timed out after
5000 ms with `exit=998 saved=0`; the fixed order exited `129 saved=1`. The fixed
fixture passed 10180 checks (149 host checks), all on invented card images.

## 2.0's cards, settings and input on the PC (m7-win20a, 2026-12-21)

Run natively at `e0134dab17`, programs built for the task's own folders:

- `run_remote.py --tests`: 16 of the 18 programs pass, the memory cards (`pc_cardtest`) and the input layer (`pc_padinput`) among them;
  `pc_cdtest` and `pc_videotest` fail only in the cases of dependencies 26 and 27.
- `run_remote.py --game`: the 3000-frame RAM hash log is identical to Linux's.
- `player20_run.py`, with the developer and with the release program: 30 checks pass. A 2.0 card appears beside a 1.0 card, the 1.0 file's
  hash stays the same, a second start does not import again, and a read-only, missing, busy or wrong-size 1.0 card behaves as
  `docs/playing.md` says. Settings, both cards and the disc work in folders with a space and letters outside ASCII.

Letters outside the PC's own code page failed before `utf8.manifest`. The runs above were made without the real 1.0.1 program. With it
(`--old`, m7-testbuild20a, the release program of `d9ee8aa76b`), 34 checks pass: 1.0.1, 2.0 and 1.0.1 again start on one set of folders, neither
changes the other's files, and 1.0.1 warns about nothing of 2.0's. Not covered: a pad in the hand, a CUE disc named by a `\` or drive path.
The launcher of the published package is started and used by `player20_run.py --package`, case `new` (m7-newstart20a, 2026-12-27).

## The published packages on Windows (m7-winpack20a, 2026-12-26)

`player20_run.py --package` ([commands](commands/release.md)) unpacks the release zips on the Windows PC and plays them, headless and in a
hidden window. On 1.0.3, 2.0-test5.1 and 2.0-test5.2:

- **Upgrades:** the new version takes the 1.0.3 settings, disc and card over once and leaves the 1.0 files as they were; a test5.1 profile is
  used as it is. The game uses them: Continue stands at the saved place with the saved zenny and items, the changed key works in the window,
  the RAM follows the saved control scheme, the Options page steps on from the saved sensitivity, and the High renderer draws every pass at 3x.
- **Paths:** a space, an accent and Japanese letters in the program's, the profile's and the disc's folder, paths over 200 characters, a
  read-only program folder and a CUE/BIN disc start, load and save.
- **Played:** the RAM hash of every pass is the Linux package's on two recorded routes: the longest with a new player's defaults (483,262
  passes, 2070 s beside a second run, never leaves the first ruin) and the one that goes farthest from a new game (95,048 passes, 201 s, 22
  areas, ends in stage 12).
- **Two copies at once:** 1.0.3 beside 2.0 plays; of two 2.0 copies on one profile the second is refused; every card stays whole.
- **Repaired here, not in test5.2:** the messages for a folder without write access, a linked folder, a card in use and too long a path now
  say what to do, and after a double click the window stays until Enter.

Not proven: a real desktop (no job of these gets the keyboard focus, so mouse aiming is not driven), the player's own `%APPDATA%` folder
(the runs set `HOME`; the case `new` sets no `HOME` and a made-up `%APPDATA%`), and a graphics card other than the PC's Intel Iris Xe.

## The Vulkan presenter (m7-winvk20a, 2026-12-22)

`MML_VK=1 make win` compiles the Vulkan presenter in (`make pc-vk-sdk` first: headers and shader compiler). It stays behind the developer
switch `MML_VK_PRESENT=1`, off by default. No program imports `vulkan-1.dll`: it is opened at run time, so the game starts on a PC without
Vulkan. `make win-check` proves this from each program's import table, and that no DLL lies beside the programs.

When Vulkan cannot be used, the game says so in one line and goes on with the standard renderer:
`pc_game: Vulkan cannot start: REASON; using the standard renderer`. If it fails later, it is started again once; the second
failure ends in `pc_game: Vulkan stopped: REASON; using the standard renderer`.

Two runs, both of `tools/pc/win/vk_run.py`:

- `--failures`: each row of `tests/vk_failures.txt` on the Windows PC with a stand-in loader (`tests/vk_fake_loader.c`) in the program's own
  folder, which Windows searches before its own; in a plain folder and in one with letters outside the code page. No screen needed. The same
  rows run on Linux in `make pc-vk-present-test` (MJS `--gpu`). A PC that has `vulkan-1.dll` in its system folder cannot show a missing one
  directly: the row "missing" gives SDL a path that does not exist, and "ours-broken" makes our own look-up fail. 2026-12-22: all 42 starts
  passed (21 rows, two folders).
- `--window`: the game with the real driver on the PC's own screen, first without the presenter (the control), then with it. Only this run
  shows the real driver, a real window's resize, minimise and full screen, and the picture itself.
  Its pictures come from the display itself (m7-winfull20a, 2026-12-29): `pc_screencap.exe` (`src/pc/win/screen_capture_win.c`, Desktop
  Duplication; `make win` builds it, no release holds it) writes the window's drawn area as a BMP, and `tools/pc/win/shot_judge.py` looks at
  it: the game's picture fills its 4:3 place up to all four edges, everything beside it is black, it has more than 16 colours and it looks
  like its reference (the title like the game's own `--dump-at` picture, a full screen and each later window like the window's picture taken
  seconds before). Beside each full-screen picture a copy from the screen (`CopyFromScreen`, what the window manager last composed) is taken
  and judged the same way; a wrong copy prints `wrong` and does not fail the run, a missing one does.
- `--first-switch`: the first full screen only. F11 at the title, then the screen 1, 3, 5 and 8 s later, each time as a copy from the screen,
  from the display, and as a copy again. A wrong picture from the display fails: a player would see it. A wrong copy beside a right display
  picture is only the screenshot.

**The small first full screen of 2026-12-29.** Twice that day (MJS 261229-190327-1198c4, 261229-194755-c9b4d2) the copy from the screen 5 s
after the first F11 under Vulkan showed the old 640x480 window with its frame in the middle of a black 5120x1440 screen, and the test of
then passed it (`ok (5120x1440, 52 colours)`). It did not come back: 7 first switches under Vulkan later that day were right in both
captures, the same program and script as in the failing job among them (MJS 261229-212039-adb49a, 261229-210726-d035de). So whether the
display itself was wrong those two times is **not known**. If it comes back, the run now fails (the judge refuses that picture by its
top and bottom bands and by its reference) and `--first-switch` answers the question in one job: the display's picture beside the copies,
and the game's own trace (`MML_WINDOW_TRACE=1`: the swapchain's size after F11, the results of acquiring and presenting, the window's events).

**The renderer line (same task).** Windows' C runtime gives `stderr` a 4096-byte buffer when it is a file or a pipe, so
`pc_game: video=... renderer=...` reached the log only when the game ended and the window run's `renderer` check failed after its 20 s.
`pc_game` now takes the buffer away at the start of `main` (Windows only; elsewhere `stderr` never has one).
