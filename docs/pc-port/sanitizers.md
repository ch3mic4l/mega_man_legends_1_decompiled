## Sanitizers

M6 exit criterion: every test and check program is clean under ASan+UBSan (r3 section D (4)). `make pc-san` builds them in their own tree,
`make pc-san-test` runs them (`tools/pc/san_test.py`; ~410 s after the build, measured 2026-10-17: `pc_functest` 354 s, its 234 functions at 12 processes at once; before m7-sanpar it was one serial process, measured on the same machine and sources at ~630 s for `pc_functest` (686 s for the whole `san_test.py`) and cut short by the first finding, so the functions after it went unchecked (a serial run to the end would take ~1,040 s: a separate figure, not the comparison); the rest ~56 s, the longest `pc_libgtetest` ~10 s and the GTE replay stream ~13 s; the sanitized tree builds in minutes after a header change, ~6 s when nothing changed).

**Flags** (`configure_pc.py --sanitize`, default build dir `build/pc-san`; the unit's flags are otherwise those of `build/pc`):
compile `-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -U_FORTIFY_SOURCE`, link
`-fsanitize=address,undefined -fno-sanitize-recover=undefined`, still `-O2 -g`. A UBSan report stops the program (nonzero exit); leak
detection is on (`ASAN_OPTIONS=detect_leaks=1:strict_string_checks=1:detect_stack_use_after_return=1`, `UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1`,
set by `san_test.py`; an existing value wins). Choices, each measured:

- **libchdr is instrumented without recover, one shift check off in one file** (m7-chdsan1): `tools/pc/build_libchdr.py --sanitize` builds the
  pinned `tools/libchdr` with `-fsanitize=address,undefined -fno-sanitize-recover=undefined`, like our own objects (whose flags above come from
  `configure_pc.SAN_FLAGS` on every game and `src/pc` object). A known upstream finding is exempted, not patched: `libchdr_bitstream.c:55`,
  `bitstream->buffer |= bitstream->read[bitstream->doffset] << (24 - bitstream->bits);` shifts a `uint8_t`, which C promotes to `int`, left by 24
  when `bits` is 0, so any byte from 0x80 up does not fit in an `int` (UBSan `shift-base`: "left shift of 165 by 24 places cannot be represented
  in type 'int'"; gcc computes the intended `uint32_t` bits). The submodule stays unedited (pinned upstream, `docs/legal.md`), so
  `tools/pc/libchdr_san.cmake`, included into libchdr's `project()` (`CMAKE_PROJECT_chdr_INCLUDE`), sets `-fno-sanitize=shift-base` on that one
  source file; every other check stays on in it and in the rest of libchdr. Step 5's CHD run proves no other report fires on the path.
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
  reads or writes a record through a cast (m2c-style, `*(s32 *)&D_800C1B10`, `(FadeCtl *)&Fade_ctl`) is reported even though the storage is `ps1ram` and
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
   cap cannot apply; measured instead, a sanitized child peaks at 40-65 MB resident (`Nearobj_append_pair` 65 MB, `Card_slot_save_load` 57 MB, `Contact_test_object` 54 MB,
   `st05_Stg_step_title_continue` 50 MB, `func_80054E54` (now `Moji_cmd_97_choice_select`) 40 MB: the five longest-running or largest), so 12 at once is under 1 GB and the CPU, not memory, is the limit
   (`--functest-jobs N` lowers it); (c) a child **fails on any sanitizer report in its output** (`functest_par.py --fail-on`, the pattern `SANITIZER_REPORT`; stderr is
   merged into the child's output) on top of functest_par's rules (exit 0, exactly one PASS line for one function with checks, no FAIL line); (d) the sanitized
   timings live in `build/pc-san/functest-times.json`, never in the normal build's file. A UBSan report halts one child, not the run, so the FAIL line is
   `pc-san: pc_functest [f1, f2] FAIL: ...` followed by every failing function's whole output. Measured 2026-10-17 on `c0eb7972`+4 header commits: 234 functions, 12
   at once, 354 s wall (the longest function, `Chase_step_toward_player_with_yaw`, 242 s; the children sum to 3,793 s); three functions fail (findings, not fixed by m7-sanpar):
   `support_func_801DA7DC` (`support/support_screen.c:1434`, a misaligned `SupDB` access: mml-coder3), `st05_func_8010FE4C` (`src/pc/functest/st05_func_8010FE4C.c:126`, removed by eaa2f76679, index 64
   out of bounds for `u32 [64]`) and `st05_Stg_turn_shoot_substate` (`st05/companion_attackers.c:662`, index -2 out of bounds for `SVECTOR [11]`).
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
   test (same code up to the stage load, 3 s more). **Then the same run on the CHD** (m7-chdsan1: `--chd disks/us/MEGAMAN_LEGENDS.chd`, log
   `build/pc-san/game-chd/pc_game.log`, same pass rules), so libchdr's decoder runs under the sanitizers; it needs only the CHD, the last line says
   `CHD game run ran` or `SKIPPED (no ...)`.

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
the runner normally never has to kill a supervisor whose child it cannot reach. On a loaded host `game_run.py` (at nice 10, under the runner's `nice -n 10`) may
not finish by the runner's deadline; the runner's forced SIGKILL then also takes every descendant of its group, whatever its session (`san_test.descendants`, one
/proc snapshot read before the kill; m7-harden6 r1: a game left running forever under contention, the cause of a merge-time flake of the test below). Chosen over a shorter caller-supplied grace (a signal during the 2 s cleanup would still
wait it out) and over the runner supervising the game's group directly (it would have to know the game's pid and `game_run.py`'s argument rules).
`tests/test_san_test.py` runs the real `run()` around the real `game_run.run()` around a game and a child that ignore SIGTERM, SIGINT and SIGHUP, the signal at the
start, in the middle and 1.5 s after start with a 1 s timeout (aimed at the 1.0-3.0 s cleanup window, which the test does not observe being entered,
so under load that case may land before the cleanup begins; m7-d16sweep4 r1, harden6 review P3): the runner ends by itself (143) and the game's processes then die with no help from the test (each wait on its condition, at most 60 s; m7-harden6 r1, before it a fixed 1.5 s and one instant look, which a loaded host broke); it fails with the old `game_run.py`. `test_the_forced_kill_reaches_a_descendant_in_a_session_of_its_own` covers the descendant kill.

**Result (M6 task 12): no finding in any program.** The one thing the sanitizer tree changed was the compiler's `-Wclobbered` analysis of
`src/pc/cdcheck/cdcheck.c` (setjmp/longjmp): the setjmp part now lives in a helper with `volatile` locals. `-Wextra` already contains `-Wclobbered`
and the runtime and the programs build with `-Wall -Wextra -Werror`, so the normal build needs nothing added; the sanitizer tree is the stricter detector.

**Result (M7 `m7-sangame`): the game under the sanitizers, two findings in two files, one defect class.** `build/pc-san/pc_game` stopped at once on UBSan's
`object-size` check at `game_states.c:121`; after that one was fixed a scratch tree with `-fsanitize-recover=undefined` (one run lists every site on
the path) showed the rest: 23 sites, all in one function, `Fade_task`. Nothing from ASan, nothing else on either path.
- `src/main/game_states.c:121` `func_800155A4`: `*(s32 *)state = 0;` with `state = &D_800C1B10` declared `s8` ("store to address ... with insufficient space for an
  object of type 's8'"). Cause: the file declared Game_work's first byte only while a `GameRec` of 0x210 bytes is
  its own type (a declaration too small; class (c)). Fix: `extern GameRec D_800C1B10;`, `state->state`; `func_800155A4` and `Game_check_soft_reset` (which reads the byte as `D_800C1B10.state`) still MATCH.
- `src/main/cd_loader.c:409-437` `Fade_task` (the fade task, FUNCTIONAL, 23 sites): `(FadeCtl *)&Fade_ctl` with `Fade_ctl` declared `s8`, and the same
  bytes also reached as `Fade_ctl_phase` (+1), `Fade_timer` (hA) and `D_80098A76` (hE). Same class. Fix: `FadeCtl` moved up and declared as the symbol's type
  (`extern FadeCtl Fade_ctl;`, its first byte `kind`), the fade task uses `c->mode`/`c->hA`/`c->hE` for those (one object instead of overlapping
  declarations); `func_80017E94` (matching) reads `Fade_ctl.kind` and still MATCHes.
After both, the sanitized game ends where the normal one does on both paths (`st00:Stg_tile_trigger_wait` today), with no report. Findings of this kind will
recur whenever a new function casts a small declaration to a record; `make pc-san-test` now catches it.

