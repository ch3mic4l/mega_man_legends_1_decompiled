## Function coverage

Which functions the game executes on its way to the title screen, the New Game menu and the first stage, as a repo tool
(`tools/pc/redux_fncov.py`, `redux/fncov_probe.lua`; `docs/commands.md` has the command row, `docs/emulator.md` "Function coverage probe" the
mechanics). It exists so the D4' choice of the first PC milestone (`docs/PLAN.md`) rests on a count anyone can repeat, and so a later run
can be compared with this one (`--json`). Tags: **[M]** measured by the committed command; **[S]** read from the built ELFs and the C
sources. Names, counts, sizes and addresses only.

**Measured at `429e228`** (2026-10-02, before the decomp merge `b03bb82`): the source classification, the asm / C counts, the asm bytes and the size buckets below describe that tree, not today's (functions have been decompiled since; the entered sets do not change). Re-run the tool for current numbers.

**What is counted.** [S] The universe: 1,147 game functions of main (982 still `INCLUDE_ASM`), 20 of `st01` (all asm), 519 of `st00`
(504), 42 of SUPPORT (39), and 538 library functions in main's `.text` envelope, 134 of which game or overlay code calls directly (`jal`/`j`
in `objdump -d`; library code calling library code is not counted). "Game function" means a function symbol that a `main/*` (or
`<overlay>/*`) unit of `objdiff.json` defines, "library" the rest of main's function symbols; asm / FUNCTIONAL / C is `tools/progress.py`'s
classification of the unit's source. [M] One Exec breakpoint per entry (1,860 addresses, four passes of 465: LuaJIT's callback limit), counted
per (smoke state, `Game_stage`, word at `0x80100000`) while gp is ROCK_NEO's. **"Has HLE"** is a rule, not a list: the library function's
name is a non-static function defined at file scope in `src/pc/psyq/*.c` (43 names today, 34 of them among the 134 called).

**Result** [M] (`redux_fncov.py`, default, 4 passes, ~7.5 min wall, smoke PASS in every pass, title @f1805 menu @f2316 stage @f2368 in all four,
so the passes agree and nothing below is run-to-run noise). Each rung includes the earlier ones; "menu" here is the one frame in which
the smoke sees the menu flag (the dwell run is below):

| rung | game functions entered | asm / C | asm bytes | asm by size (≤64 / 65–200 / 201–400 / 401–1000 / >1000) | library entered: with HLE / without |
|---|---|---|---|---|---|
| boot (LOGO state: ROCK_NEO up to the title overlay's load) | 85 (main 85) | 67 / 18 | 19,776 | 12 / 28 / 17 / 6 / 4 | 28 / 35 |
| title (PRESS START) | 249 (main 235, st01 14) | 215 / 34 | 79,084 | 30 / 74 / 57 / 33 / 21 | 32 / 55 |
| menu (flag frame) | 250 | 216 / 34 | 80,448 | 30 / 74 / 57 / 33 / 22 | 32 / 55 |
| stage-load (STAGE state, title overlay still loaded) | 254 | 220 / 34 | 81,504 | 30 / 76 / 58 / 34 / 22 | 32 / 55 |
| first stage (1,200 live frames) | 329 (main 272, st01 14, st00 43) | 290 / 39 | 109,072 | 49 / 99 / 68 / 44 / 30 | 32 / 61 |

**With the menu held** [M] (`--menu-dwell 300`: 300 vsyncs with no input once the menu flag appears; the passes agree again, title @f1805 menu
@f2316 stage @f2668, the stage 300 vsyncs later): every rung has the same counts as above. The 56 functions the dwell executes (196,162
entries) were all entered before it, so **the title screen and the New Game menu are one milestone in code terms: the menu adds exactly one asm
function to the title screen, `Title_menu_tabs_draw` (1,364 bytes), the one the menu's single flag frame already shows.** The four asm functions
that appear after the CROSS with the title overlay still loaded (`Load_screen_task` 132, `Load_screen_begin_step0` 256, `Load_screen_step_grey_overlay` 476,
`Load_screen_quads_init` 192 bytes) belong to the stage load. The first stage adds 75 functions (70 asm, 27,568 bytes), 43 of them in `st00`.
Inside the one phase STAGE one function differs between the two runs (asm 83 / C 16 without the dwell, 84 / 15 with): that phase is the stage
load, whose timing the dwell moves; the rungs are the same.

**Limits.** One run in which nobody plays: the first stage's opening (20 s), the title opening, a START tap. The counts are a lower bound for
what a stage needs, not the cost of "a stage". An entry probe does not see a function entered only by a jump into its middle, and library
functions the game reaches only through other library functions or through a function pointer are not listed (only direct calls from game code).
A function not entered is not shown to be unneeded. "Without HLE" says no PC runtime function of that name exists; it does not say a stub would
be safe (the libsnd calls return values some callers use, D9). In the output, "entries at an address that is no function of the overlay loaded
then" are hits at an address that is an entry of the *other* stage overlay (both are linked at `0x80100000`), i.e. the loaded overlay is
mid-function there: 14,551 in the MENU phase and 817 in LIVE in the default run, none counted as a function.

Pure-Python parts and the runner with Redux mocked: `tests/test_redux_fncov.py`.

