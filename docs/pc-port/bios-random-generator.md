## BIOS random generator

`rand` is the BIOS call A(2Fh) (main's 16-byte wrapper at `0x8007FE50`: `li t2,0xA0; jr t2; li t1,0x2F`), `srand` A(30h). Under `VERSION_PC` the game's `rand` was the host's glibc one
(`nm -D build/pc/pc_game` showed `U rand@GLIBC_2.2.5`), so every random decision of the stage, and the pass the stage rung stops at, depended on the host. Task psxrand r1.

**Survey** (`build/us/main.elf`, the 44 overlay ELFs, `logo.elf`, `objdump -d`; facts only). `rand`: 41 `jal` sites in 16 functions of main and 989 in 32 of the 44 overlays (the stage overlays and
four SHL ones; none in LOGO, SUPPORT or `st01`). **`srand` is never called**: main has 13 `li t2,0xA0` wrappers and none has `li t1,0x30`, no overlay or LOGO has one of its own. The game
therefore runs on whatever state the BIOS holds when it starts. On the rungs of `build/pc/fncov/default.json` `rand` is entered only at the **stage** rung (not boot, title, menu or stage-load);
in the boot smoke it is called 27 times in the first stage (window `0x13`, from three sites of the effect code in `st00`, nine times each).

**Spec.** psx-spx, "BIOS Misc Functions": `rand` advances the generator as `x = x * 41C64E6Dh + 3039h` and returns the 15-bit value `(x / 10000h) AND 7FFFh`; `srand(seed)` changes the current
32-bit value. psx-spx says nothing about the value held at start-up.

**Measurement** (`.venv/bin/python tools/pc/redux_rand.py`, `redux/rand_probe.lua`, `tools/pc/redux/rand_player.S`; `docs/emulator.md`, "BIOS random generator probe"). Black box: our own PS-X EXE
makes the two BIOS calls the way every program does and stores `v0`; nothing of the BIOS is read. Plan: the first 64 `rand()` after the EXE starts, then for 11 seeds (0, 1, 2, 3, 0x7FFF, 0x8000,
0x12345678, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xDEADBEEF) `srand(x)` and 40 `rand()`, `srand(1)` twice with 8 each, and a `rand()` after two `srand` in a row: 536 steps, 14 cases, two runs
that agree. Results, on the BIOS this checkout's Redux loads, **`Scph7001.bin` (SCPH-7001, US, the user's own file in `bin/pcsx-redux`, not OpenBIOS)**:
- every `rand` result of every case equals psx-spx's formula (521 results); `srand(0)` and `srand(0x80000000)` give the same sequence (bit 31 never reaches an output bit);
- `srand` returns nothing (`v0` is whatever the register held; the C side is `void`);
- **start value: `0x00AFB97F`** (found by lifting the 31 observable bits; the first results are `0C90 71E3 427E 7A10 6194 3B38 078B 49FD`); it does not depend on the time since the start (the same 64
  results after a 100,000,000-iteration spin);
- the game's own first `rand()` in a boot from the disc image (LOGO, then `ROCK_NEO.EXE`; `redux_rand.py --game`, the boot smoke with `redux/rand_game_probe.lua`) returns `0x0C90`, and the 27
  calls up to the end of the smoke are the first 27 values of that sequence: nothing draws before the game does, so that is the state the game starts with. `build/pc/rand/game.log` has them.
- **OpenBIOS** (`redux_rand.py --bios bin/pcsx-redux/src/mips/openbios/openbios.bin`): the same formula in all 14 cases, start value **0**. The only difference between the two BIOSes is the start value.

**What differs from Redux's BIOS, and the choice.** psx-spx is silent about the start value, so it cannot decide; the two BIOSes Redux can run differ. **User ruling 2026-10-04: Redux measurements use the user's `Scph7001.bin` (which Redux loads on its own here), documented here and in `docs/emulator.md` ("Which BIOS Redux runs"); a machine without the file falls back to OpenBIOS and a probe says which BIOS it ran on; the PC's start value stays `0x00AFB97F`.** The PC takes the Sony BIOS value
(`PC_RAND_SEED_INITIAL = 0x00AFB97F`, `src/pc/runtime/kernel.h`): it is a retail console's BIOS, and the game was measured to start from it through the disc boot. Whether another retail BIOS
revision holds the same value is not known. `redux_rand.py` now records the loaded BIOS in the evidence of both modes (`build/pc/rand/redux.rand`: a `bios` line; `game.log`: its first line) and forwards `--bios FILE` in both; a game run on OpenBIOS fits the sequence from `0x00AFB97F` and so fails by design (its start value is 0). Changing the value is a one-line change, and a stage's random sequence is a pure function of it (and of the number of earlier calls: none).

**BIOS of the other measured records** (survey 2026-10-04, facts only; the survey is of the tools as they were that day, and from the change of task biosid r1 on, 2026-10-04, **every** Redux tool records the BIOS it ran on in its retained evidence, see `docs/emulator.md`, "Which BIOS Redux runs": records made earlier keep the facts below). `Scph7001.bin` has been in `bin/pcsx-redux/` since 2026-09-26 19:41; the only retained Redux log that
shows OpenBIOS is `build/trace/stdout.log` (2026-09-26 13:34, the loader tracer). Every Redux probe tool was first committed on 2026-10-01 or later, so each ran after the file was there. **No tool writes the BIOS into its own
retained evidence** except `redux_rand.py`; the other tools keep Redux's stdout (which has the `Known BIOS detected` line) only when `--log FILE` is given, and `redux_libcd.py`, `redux_libcard.py`, `redux_libgpu.py`
have no `--log` at all (their probe log never holds Redux's stdout). Retained logs that name the BIOS (all `SCPH-7001 (US) (502224b6)`): `build/pc/gte/redux.log` (2026-10-02, GTE vectors), `build/pc/otmap-redux.log` and the two
`otmap-review-r1*` ones (2026-10-02, OT map), `build/pc/libsnd-redux.log` (2026-10-03, libsnd), `build/pc/rand/redux.log` (2026-10-04). Retained logs that do **not** name it: `build/pc/libgpu/*.log` (2026-10-02),
`build/pc/libcd/main.log` (2026-10-03), `build/pc/kernel/kernel.{log,json}` (2026-10-04), `build/pc/libcard/*.log` of that day (**historical**; `redux_libcard.py`'s own `pcsx.json` names no BIOS, and **that** is the effect that was not checked here: measured 2026-10-06, task m7-card-t1, a run with no `-bios` is **OpenBIOS even with `Scph7001.bin` beside the binary**, so those five captures ran on OpenBIOS: the BIOS of the old libcard captures is **inferred** (their `InitPAD` cycle count equals an OpenBIOS run's, 167,611, against 39,324 on SCPH-7001), not recorded; the sixteen captures of `build/pc/libcard/` from 2026-10-06 on **record** theirs in `<variant>.bios`, `bios SCPH-7001 (US) (502224b6) [Scph7001.bin]`, the tool passing `-bios`; the exception to the survey's "every tool ran on the retail BIOS" is therefore `redux_libcard.py` before that date, and **only** it: the other tools' `pcsx.json` handling was not examined and `redux_rand.py` measured the opposite for a scratch directory without a `pcsx.json`), `build/pc/fncov/pass*.log`
and `default.json` (2026-10-03), `build/pc/ramhash/` and `build/pc/frame/run*.log`, `redux.json` (2026-10-03/04). The records of `docs/pc-port.md` whose numbers can depend on the BIOS: the libgpu record (the BIOS part of `ResetGraph`:
`gp0 000976d0`), libcd (interrupt and event delivery through the kernel; the controller's own timing is Redux's), kernel and events (`ChangeTh`/`CloseTh`/event returns and their order), the memory-card record (event
durations, 71-72 vblanks per `_card_load`), the boot-rung RAM comparison and the m7-timing figures (the BIOS return address `0x80098730` = `0xBFC03D60`, BIOS-written words `D_80090EB8`/`D_80090EC0`, the memory-card
wait before pass 1, vblank placement), the fncov counts (only through that wait) and the generator's start value. The GTE, software-GPU, XA, libsnd and libgte-matrix comparisons do not involve the BIOS. A re-run with the BIOS
recorded (`--log`) would settle each; none was made.

**HLE.** `psyq_rand()` and `psyq_srand(u32)` in `src/pc/psyq/libkernel.c` (BIOS calls, with the other kernel HLE): one 32-bit native `static` state, the formula above. The game's source keeps
`rand()`; `include/psyq/libc.h` maps it to `psyq_rand` under `VERSION_PC` (the pattern of `ccos` in `libgte.h`), and `tools/pc/closure.py` has `psyq_rand` in `NATIVE_ALIASES`: the library function `rand`
(`0x8007FE50`) is HLE'd, its R4 entry is `psyq_rand`, and a reference to the host's `rand` is an error. `nm build/pc/pc_game` shows no `rand`. `psyq_srand` has no game caller (`srand` is not a main
symbol, so no alias or R4 entry); it exists for the tests and a later caller. **Where the state lives:** native, not in `ps1ram`. On the PS1 it is in the BIOS's kernel RAM, which no game code reads
(the survey: no store or load of the game touches it, the game only calls the BIOS), and the kernel pages are excluded from `make pc-ramhash` already, so nothing changes there; a native word keeps
the generator out of the layout the kernel block fixes. `pc_kernel_init` does not reseed (a program start does not reseed the BIOS either); a test seeds with `psyq_srand`.

**Tests.** `pc_threadtest` (`make pc-test`, `make pc-san-test`): the start value's first 8 results, the ANSI C sample sequence for seed 1 (16838, 5758, 10113, 17515, 31051, 5627: the same formula, hand-derived
independently), seeds 0, 0xFFFFFFFF and 0x80000000, reseeding, the 15-bit range over 200,000 draws; `pc_threadtest --rand-replay IN OUT` plays a plan of `op arg` lines. `redux_rand.py` plays the
same 536-step plan through it (`build/pc/pc_threadtest`, built by `make pc`) and compares the 521 `rand` results with Redux's: `MATCH pc (521 rand results equal)`; with `--bios openbios.bin`
the comparison is skipped with a note (the start values differ). `tests/test_redux_rand.py` (plan, model, the start-value search, the setup errors, static checks of the guest and the Lua) and
`tests/test_closure.py` (the alias: HLE, and the error for a direct reference).

**Stage path after.** `tools/pc/game_run.py --press cd:9+400 START --press cd:9+700 CROSS --frames 0 --timeout 600 --trace-state` still ends at `pc_missing_func: st00:St00_spawn_effect_random_x` (140 bytes
asm); by `--frames` bisection the stop moved from pass 4887 (host generator, bisected again on the unchanged tree: 4886 reached, 4887 stops) to **pass 4889** (4888 reached). The stop is the first
effect-spawn draw (`rand() % 6 == 0` in `func_801131D8`) that comes out as a spawn; it is now a function of the measured sequence, not of the host.

