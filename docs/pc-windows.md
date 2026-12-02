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
make pc && make win-run WIN_DIR='C:\MML1\mml-<task>'     # copy to the PC, the six tests, pc_game's ramhash log vs Linux's
```

`configure_win.py` uses `configure_pc.py`'s source lists and flags, with the differences its docstring lists: MinGW's tools, no
`-fno-pie`, `-D__USE_MINGW_ANSI_STDIO=1 -Wno-format -mcmodel=small`, the Psy-Q `EnterCriticalSection`/`ExitCriticalSection` renamed
(they collide with kernel32's), `src/pc/win/posix_compat.h` force-included, `src/pc/win/*.c` in place of the card host and the Jev
link, `-static` links with `-mconsole`. The overlays go through `tools/pc/win/ovl_link_win.py` (ovl_link.py with MinGW's ld, objcopy
and nm). The two generators run on the Windows build's own COFF objects (dependency 21, m7-wincfg1): see "Standalone configure" below.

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
| 1 | `long` is 64 bits (`STG_OFF`'s pointer-to-`long` cast; 4,805 errors under LLP64) | `STG_OFF` PC arm: `__builtin_offsetof` (stgrec.h, plwork.h, support.h; PS1 tokens unchanged) | `make pc-check` runs `tools/pc/windows_lint.py`: every single-long cast is audited; callmap host addresses use `PRIxPTR` |
| 2 | ELF section syntax `@nobits` (`ps1ram`, `PRIM_BUF`) | `PC_NOBITS_SECTION` in ps1ptr.h (`"bw"` on PE/COFF); `arena.ld`'s INSERT AFTER works unchanged | none |
| 3 | `ucontext` + `mmap` coroutines | coro.c Windows backend: a hand-written x86-64 context switch (Win64 callee-saved registers, xmm6-15, MXCSR, x87 control word) on a VirtualAlloc'd stack with a guard page; the TEB's stack bounds are swapped with the stack | SEH unwinding across coroutine stacks is not needed today; a crash handler would need it |
| 4 | weak symbols pull archive members (the missing-function stubs) | the stubs are plain definitions on Windows (`PC_MISSING_STUB`) | none while no test overrides one (see 22) |
| 5 | `__start_`/`__stop_` section bounds (missing-function attribution) | placeholders; the attribution check compares nothing on Windows | a linker-script symbol pair or a registry table |
| 6 | `execinfo.h` backtrace | `CaptureStackBackTrace` captures frames; serialized DbgHelp `SymFromAddr` names native frames after the existing game R4 lookup | native `pc_backtracetest.exe`; symbols remain best effort |
| 7 | `fork` (abort, guard-page, WAV signal-end test cases) | those cases are skipped on Windows with a printed line | a child-process mode: the test re-runs itself with `CreateProcess` and an argument naming the case |
| 8 | symbolic links, `lstat`, `O_NOFOLLOW` (output path rules) | links are refused (EPERM), `lstat` is `stat`; the WAV path rule's symlink case is skipped | refuse reparse points (`GetFileAttributes` + `FILE_ATTRIBUTE_REPARSE_POINT`, `GetFinalPathNameByHandle`) |
| 9 | files are binary | `O_NOFOLLOW`/`O_CLOEXEC` carry `_O_BINARY` (every runtime `open` names one), `binmode.o` for stdio | none |
| 10 | `stat` reflects writes at once; `st_dev`/`st_ino` identify a file; `rename` replaces | `pc_win_stat`/`pc_win_fstat` read size and identity through a handle (volume serial, file index folded to 16 bits); `rename` is `MoveFileEx(REPLACE_EXISTING)` | compare the full 64-bit file index through a platform call instead of `st_ino` |
| 11 | C11 `fopen` mode `"x"` (player config) | `pc_win_fopen` maps it to `O_CREAT\|O_EXCL` | none |
| 12 | `pwrite`, `getline`, `setenv`, `mkdir(path, mode)`, `fsync`, `fchmod`, `realpath`, `NAME_MAX`, `geteuid` | stand-ins in `src/pc/win/posix_compat.{h,c}` | `pwrite` as `WriteFile` with an OVERLAPPED offset (thread-safe) |
| 13 | `/proc/self/maps` (threadtest's leak check) | `pc_win_mapped_bytes`: a VirtualQuery walk | none |
| 14 | glibc printf (`%zu`, `%p` with `0x`) | `-D__USE_MINGW_ANSI_STDIO=1`; `ps1_from_host` prints `%#llx` | `-Wno-format` hides format checks on Windows only: keep the Linux build's checks as the gate. **Confirmed (m7-wincfg1, 2026-12-01):** `build/pc/build.ninja` has no `-Wno-format` and 1,275 compile edges with `-Wall -Wextra -Werror` (`-Wall` enables `-Wformat`; a `%d` given a `long` fails the Linux build with `-Werror=format=`) |
| 15 | Psy-Q names clash with Win32 (`EnterCriticalSection`, `ExitCriticalSection`; `OpenEvent` in a TU that includes `windows.h`) | `-D` renames on Windows; no Psy-Q-facing TU includes `windows.h` | `make pc-check` runs the `windows-header` lint; coroutine stack mapping goes through `src/pc/win/stack_map_win.c` |
| 16 | the medium code model's `.refptr` stubs break the overlay merge | `-mcmodel=small` | none |
| 17 | memory card host (flock, signals) | `card_host_win.c`: `LockFileEx` sidecar, `FlushFileBuffers`, same-directory `MoveFileEx(REPLACE_EXISTING\|WRITE_THROUGH)`; native `pc_cardtest` | file-backed cards and save/Continue parity; see Windows memory cards below; output-alias confinement still depends on rows 8/10 |
| 18 | the Jev link (FIFOs, `poll`) | `jev_link_win.c` refuses `--jev-live` | named pipes, or leave Linux-only (a developer tool) |
| 19 | player paths from `HOME`/XDG | works (Windows sets `HOME` for OpenSSH; the config went to `%USERPROFILE%/.config/mml-pc`) | `%APPDATA%\mml-pc` via `SHGetKnownFolderPath`, when `HOME` is unset |
| 20 | `PC_REPO_ROOT` is a compile-time absolute Linux path | `--repo-root /mml` at configure time; `realpath` returns drive-less `/`-rooted paths on the current drive | find the data root at run time (beside the `.exe`, or the launcher's choice) |
| 21 | the generators `gen_syms.py` and `closure.py` read ELF | **done (m7-wincfg1):** `gen_syms.py --nm` and `closure.py --binutils --libc mingw --rename` read the COFF objects through MinGW's nm/objdump; the Windows build configures and builds alone, its generated files byte-identical to Linux's | none |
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
| 1 | Make the Windows configure standalone: read symbols with `nm` in gen_syms.py/closure.py (dependency 21); a `make win` target and a `make win-check` that only cross-compiles | M (1 day); **done (m7-wincfg1, 2026-12-01)**: `make win`, `make win-check`, `make win-run`, the farm's `win-check` (see "Standalone configure") |
| 2 | Run `pc_game.exe` windowed on the PC: SDL video, WASAPI audio, a pad; the user's first look (dependency 24) | S (half a day + user check) |
| 3 | The ImGui launcher in the Windows build (dependency 23) | S |
| 4 | Windows card host and native `pc_cardtest` implemented (dependency 17); `card_run.py` validates the release card-attack New Game/save/Continue leg against Linux | implemented; validation in the wincard1 report |
| 5 | Data root and player paths: find the disc and the data beside the `.exe`, `%APPDATA%` for the config (dependencies 19, 20) | S |
| 6 | Symlink/reparse-point refusal and full file identity for the output path rules (dependencies 8, 10) | S |
| 7 | Child-process test mode for the fork cases (dependency 7) and the remaining test programs (gputest, cardtest, xatest, ...) on Windows | M |
| 8 | Release replay on Windows: `release_check` milestones through `run_remote.py`, comparing ramhash logs with Linux's | M |
| 9 | `pc_functest` on Windows, or a recorded decision to keep it Linux-only (dependency 22) | M (or a ruling) |
| 10 | Backtraces and Windows portability audit implemented (m7-winpack1); zip packaging awaits the relpack1 shared packager and wave 1 launcher/data-root dependencies on master | integration pending |

## Standalone configure (m7-wincfg1, 2026-12-01)

The Windows build no longer needs a Linux PC build. `configure_win.py` gives `build/win/build.ninja` the two generator edges itself:

- `gen_syms.py --nm <MinGW>/x86_64-w64-mingw32-nm` writes `build/win/syms.ld`. Only the PC objects' defined names come through nm
  (`nm -f sysv`); the PS1 ELFs are read as before.
- `closure.py --binutils <MinGW>/x86_64-w64-mingw32- --libc mingw --rename EnterCriticalSection=PsyQ_EnterCriticalSection --rename
  ExitCriticalSection=PsyQ_ExitCriticalSection` writes `build/win/closure/`. Symbols come through `nm -f sysv`; sections and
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
  folder on the PC and also sets the programs' `PC_REPO_ROOT` (`C:\MML1\mml-x` → `/MML1/mml-x`). The default folder is
  `C:\MML1\mml` (`run_remote.py`; winspike1's `C:\mml` moved there on 2026-12-01). Each task uses its own `C:\MML1\mml-<task>`.
- **Farm:** `tools/pc/pc_farm_build.py --win-check` runs `win_check.sh` from the packed tree alone (no `build/pc`) with the farm's
  MinGW-w64 at `/farm/home/chris/tools/mingw-w64`, `--where nfs`. It fetches `build/win/*.exe`. `tools/ci_local.sh --steps
  ...,win-check` runs it, and so does `tools/servbot_farmtest.sh REV STEPS`. It is not in the default farmtest steps; the
  orchestrator decides that.
- **Farm to the PC in one command** (m7-winspike1fix1): build on the farm, fetch, copy, run, compare:

  ```
  .venv/bin/python tools/pc/win/run_remote.py --farm --tests --game --dir 'C:\MML1\mml-<task>'
  ```

  `--farm` deletes `build/win/pc_*.exe`, runs `tools/pc/pc_farm_build.py --win-check --repo-root /MML1/mml-<task>` (the folder's
  drive-less path, the programs' `PC_REPO_ROOT`), prints its `pc-farm-build: PASS (...)` line and then does the usual copy and runs.
  It needs `make` (build/us, packed for the job) and, for `--game`, `make pc` (`build/pc/pc_game`, the Linux side of the ramhash
  comparison); no local MinGW or `build/win/build.ninja`. A farm verdict other than PASS is a setup error (exit 2; nothing is copied).
  `tests/test_run_remote.py` covers the path with the farm and ssh stubbed.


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

Integration still requires the separate m7-winpaths1 output-confinement work
(rows 8/10): the inherited common output-name comparison is case sensitive and
its stat identity is folded. The card host itself checks full 64-bit file indexes
and case-insensitive reserved names between slots; that does not repair the
program's cross-subsystem output comparisons. Do not treat this task as evidence
that every Windows output alias is safe. Native host tests cover file size,
read-only images, junction refusal, hardlinks, locked second openers, scratch,
write failure/retry, interruption boundaries and deferred/ignored CRT signals.

A build blocker inherited after the spike is handled only in the Windows
configuration: `game_80064060.c`'s offset assertion casts the constant offset to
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
