## Closure

Which functions the PC game program needs and what stands in for the ones that are still assembly (M7 study task 8, `.team/m7-design-r1-report.md`
D.4, E and G.1; D-M7 in `docs/PLAN.md`). Under `VERSION_PC` `INCLUDE_ASM` is empty, so every function that is still asm is an undefined symbol of
`libgame.a`. `tools/pc/closure.py` reads what the link needs and writes the C that satisfies it, so the program links on every commit and stops, loudly,
at the first function that is not C yet. Tags: **[S]** read from the build tree, **[M]** measured by running the command named.

**What is generated.** [S] `build/pc/closure/` holds three files, each rewritten only when its content changes (the ninja rule has `restat`, so an
unchanged result relinks nothing): `stubs.c`, `r4_main.c` and `closure.json` (schema 1: inputs, the entry, counts, the walk, the stubs with
index/address/size and whether C code refers to them, the external symbols by class, the library names by class, and every game function with
address, size, tier and kind; no timestamps, no host paths, sorted). `stubs.c` and `r4_main.c` are compiled with the runtime's flags plus `-fno-builtin
-foptimize-sibling-calls` into `libpcstubs.a`. A generated file is a build product under `build/`, never committed.

**The inputs.** `libgame.a` (symbols and relocations of each member; the archive has the 14 main objects and the 44 overlay objects, several of them
named `text.o`, so the reader keeps every member and does not look names up), `libpcrt.a` (what the runtime defines), `build/us/main.elf` (function
symbols, addresses, sizes; the data symbols as `gen_syms.py` reads them), `objdiff.json` (which `main/*` units are game code, the rest of main's
function symbols are the Psy-Q library), the tier of each function from the C sources (`tools/progress.py`'s scan through `redux_fncov.source_tiers`: never
from the function-coverage JSON, whose tiers are the ones of the day it was measured) and the HLE rule of `redux_fncov.hle_names` (a non-static function
defined at file scope in `src/pc/psyq/*.c`; `closure.py` reuses it, there is no second implementation).

**The walk.** [S] The objects are built with `-ffunction-sections -fdata-sections` and linked with `--gc-sections`, so what the link needs is the part
of the relocation graph reachable from the roots, not every undefined symbol of every member. The roots are the sections of the game functions that are C
(a function is C when its tier is FUNCTIONAL or MATCHING: everything the R4 table points to), the entry symbol `main_TEXT_START` (a marker aliasing
`Game_run_frame_loop`, the game's `main`) and `--root NAME` if given. Every undefined symbol reached is classified:

| class | what | treatment |
|---|---|---|
| runtime | defined by `libpcrt.a` (the HLE, the kernel, the GTE...) | nothing; a name both archives define is an error |
| data | a main data symbol (`D_8...`, `jtbl_*`) | nothing: `syms.ld` provides it at `ps1ram + offset` |
| libc | a host libc function (`memcpy`, `memset`...; read from the host's libc, ifuncs included) | nothing |
| toolchain | `__asan_*`, `__ubsan_*`, `__stack_chk_*`... | nothing |
| asm | a game function of main whose tier is asm | a stub in `stubs.c`: `pc_missing_func(i)` |
| lib-nohle | a Psy-Q library function of main with no HLE | a stub in `stubs.c`: `pc_missing_lib(i)` |
| anything else | a function of an overlay named from main (or from another overlay), an unknown name, an address in an overlay window | **error**: the list on stderr, exit 1, nothing written |

The other errors (all exit 1 with every finding listed, nothing written): a function the source says is C but `libgame.a` does not define, one the
source says is `INCLUDE_ASM` that `libgame.a` does define, a name defined by both libgame and libpcrt, a game function that is still asm and whose name `libpcrt.a` defines (its stub would sit next to
the runtime's definition and the archive group would pick one by extraction order; the runtime does not override game functions anywhere, so
there is no "runtime wins" rule), two game functions of main at one PS1 address (the R4 table is keyed by address; no alias policy; `main.elf` has none today),
an HLE name that `libpcrt.a` does not define, an entry that is not a game function. An archive that does not match the sources (a member without a source file) is a setup error, exit 2: run `make pc`
first. Also an error is a reference from main to an overlay symbol (a name `<id>__NAME`): main reaches the overlays through addresses and the R4
tables only. The overlays themselves are in "Overlays" below.

**Library calls without an HLE: this replaces the study's error rule.** The study (E.2) made a `lib-nohle` symbol a generation-time error. That cannot
stand once every main game function is in the R4 table: every library call the *whole* game makes, not only the ones a rung enters, would need an HLE
before the program linked at all. A `lib-nohle` symbol gets a stub instead, and the stub **always aborts**, with `pc_missing_lib: <name> (0x<addr>,
a Psy-Q library function with no HLE)`, also under `MML_PC_MISSING=log`: a game stub may return 0 in survey mode (see below) because the next
function is the thing being measured, but a library function that does not exist cannot return a value some caller relies on (the libsnd calls
do, D9), so a survey run must not step over it. They are listed apart in `closure.json` (`stubs_lib`) and in the report. The rung report's
"without HLE" line is tasks 5 and 6's work list: the library names the rung enters.

**Link order and why.** [S] `pc_game` is linked as `pc_main.o`, then `--start-group libpcrt.a libgame.a libpcstubs.a --end-group`, then `syms.ld`,
`-T arena.ld`, `--gc-sections`, no SDL3 yet (task 11). `libpcstubs.a` holds only definitions of symbols the game objects leave undefined, so it
resolves them last: a stub never shadows a C definition (a name defined in both would be the error above). The group is needed because `libgame.a` calls
the HLE (`libpcrt.a`) and the HLE calls into the game's data and into the table. The other programs (`pc_selftest`, `pc_threadtest`, the check programs)
do not link `libpcstubs.a` or the table: `libpcrt.a` has the table's code (`r4.c`) but no table, which is what keeps their behaviour and tests unchanged
(next section).

**Survey mode.** `MML_PC_MISSING=log` makes `pc_missing_func` print its line once per function and return 0 instead of aborting. It is a measuring
tool (what comes after the first stop? how many distinct asm functions does a rung hit?), never part of a check: a function that returns 0 for a
function that should have done work breaks any contract the caller has, so the run says nothing about correctness. Other values of the variable are
an error (the abort names the accepted values). `make pc-game` forces `MML_PC_MISSING=abort` for its child, whatever the environment says.

**How to read a stop line.** `make pc-game` runs `build/pc/pc_game` (output in `build/pc/pc_game.log`) under a timeout and prints one line:

- `pc-game: stopped at pc_missing_func: func_80012938 (0x80012938, 80 bytes asm)`: the game reached an asm function. The lines under it in the log give the
  thread (the handle of the running coroutine, or "the scheduler/main thread") and the return addresses translated to names (best effort: the nearest game
  function at or below the address within 16 KiB; the stubs and the abort code live in the linker section `pc_missing` and their own frames are skipped, so the
  first name is the game function that entered the stub; an inlined function shows its caller; a sanitizer runtime frame may show as a bare address). **That function is the next to decompile**
  for the PC build to get further; `closure.py --report` says in which rung it was first entered.
- `pc-game: stopped at pc_missing_lib: __main (...)`: the game reached a library function with no HLE (tasks 5 and 6).
- `pc-game: exited with status 0`: the program ran to its end.
- `pc-game: FAIL (...)`: an exit by any other signal (a segfault, a sanitizer trap), a nonzero status, a hang past the timeout, or an abort that is
  not one of the two stop lines above (an R4 miss, a `ps1_fatal`: its own message is shown): a bug in the port, not progress. A stop line counts
  only as the *only* one in the log and the last thing but its own `thread:`/`from:` lines: another message after it (`ps1: ...`, an assertion), or a
  second stop line (a stub that returned), is a FAIL. A timeout, or SIGINT/SIGTERM/SIGHUP to the runner, stops the program's whole process group
  (SIGTERM, SIGKILL 2 s later, also when the leader already exited) and the runner exits 128+n.

[M] Today (`make pc-game`): `pc-game: stopped at pc_missing_func: Cd_state_read_range (0x8001B89C, 688 bytes asm)`. The boot rung and the title's 14 st01 functions run as C (the overlay lookup of "Overlays" serves them). The stop before it, `CloseTh` on the running thread (`Thread_exit`, a task ending itself, called from the fade task `Fade_task`), is fixed in the kernel HLE ("Kernel and events"); the one before that was the HLE's stop for `ratan2(0, 0)`, which the original does not have: it returns 0 there ("libgte set-up and libsys").

**`closure.py --report [--log FILE]`.** [S] Per rung of the function-coverage JSON (default `build/pc/fncov/default.json`, from
`tools/pc/redux_fncov.py --json`): the main game functions the rung enters, how many are C (any tier; how many FUNCTIONAL), how many are stubs
and their bytes, the stubs by size (the largest `--limit`, all with `--names`), the overlay functions entered per overlay (C / stubs; see "Overlays"), the
library functions entered split with HLE / host libc / without HLE, and the names without. With `--log` (a `pc_game` log) the last line says where the
last run stopped and in which rung that function was first entered. The tiers come from the closure (current sources), the names from the JSON; it is a
pure function of the build tree and the JSON. `tools/next.py --rung NAME` ranks only the still-asm functions of a rung (`--fncov FILE` for another
JSON), which is how the decomp lane works the ladder.

[M] Today's totals (`closure.json`; the overlays' are in "Overlays"): 1,147 game functions of main, 402 C (156 FUNCTIONAL, 246 MATCHING) and 745 stubs, of which 64 are referenced by C code; 7 library stubs; the R4 table has 1,251 entries (402 C, 745 stubs, 104 HLE'd library functions) and 434 library names; the walk takes 429 sections of the 14 main members from 402 roots; the externals are 751 data, 7 lib-nohle, 3 libc, 106 runtime. The boot rung enters 85 game functions (all C), 63 library functions with HLE and none without; the title rung 235 (234 C, 1 stub of 688 bytes of asm) and 87 library functions with HLE, none without.

### R4 table

[S] `r4_main.c` defines `pc_r4_main`, a `Ps1FnTable`: a sorted array of `{u32 addr; void (*fn)(void);}` for every game function of main (the C
definition, or the stub when the function is still asm) and for every library function that has an HLE; the names in parallel (for messages); and a list
of the other library functions' addresses and names (so a miss can say "that is a library function without an HLE"). `src/pc/runtime/r4.c` holds the
code, `include/ps1ptr.h` the interface:

- `pc_ps1_fn(addr)` (what `PS1_FN` calls): a binary search; a hit returns the function. A miss aborts with the address and the nearest names below and
  above, "Psy-Q library function X, which has no HLE" for a library entry, or, for an address from `0x800D8800` (`PS1_OVL_WINDOW_FIRST`, the first
  overlay window) up, the overlay lookup of "Overlays" below.
- `pc_ps1_fn_addr(fn)` (`PS1_FN_ADDR(f)`: the reverse, for a native function pointer that C code must store as a PS1 address, e.g. a callback for
  `OpenEvent`): a linear scan by pointer; a miss aborts ("not in the table"). The scan is for rare calls; a call per frame would deserve a hash.
- `pc_r4_install(&pc_r4_main)` registers the table; `pc_game`'s `main` does it first.

**Why an installed pointer, not a weak symbol.** A table found by link order or by weak symbols works in whichever program happens to link the
generated file and silently does not in another; an explicit `install` is a line anyone can read, and the programs that do not call it (`pc_selftest` and the
rest) keep the old behaviour exactly: with no table, `pc_ps1_fn` aborts with `R4: no native function registered for PS1 address 0x...` whatever the
address, the message the selftest and the sanitizer controls check, and `pc_ps1_fn_addr` aborts with "no function table installed". Those checks still
mean what they did: no table is registered, so every address must fail.

**Not here yet.** Callers of `PS1_FN` that read the table before `pc_game` installs it (there are none: `main`
installs it before `pc_kernel_init`). The table is a plain array in `.rodata`: no relocations beyond the function pointers, nothing the loader writes.

### Typed twins

[S] A handler address in disc or overlay data is called through `PS1_FN(T, v)`, and `tools/tablecheck.py` checks that the C definition of the handler has exactly the type `T`
(a call through another function type is undefined on the host, an empty body or not). One function can be reached by dispatchers of different types:
`Scene_idle_handler` (`src/main/scene_script.c`, empty, no C caller) is the filler entry of 95 handler tables in 23 overlays, called as `void(StgRec *)` (51 tables, 17 overlays),
`void(TitleCtl *)` (38 tables, 5 overlays: st03, st05, st06, st07, st13) and `void(s32 *)` (6 tables, st0f). Every overlay has one dispatcher type for it. The PS1 passes whatever
a0 holds, so one definition serves all; the PC has **one definition per type**:

- `Scene_idle_handler(TitleCtl *)` stays the main function (the R4 table maps the address to it), and `src/pc/runtime/fntwins.c` defines the twins `Scene_idle_handler_stg(StgRec *)` and
  `Scene_idle_handler_s32(s32 *)` and the table `pc_fn_twins` (`PS1_FN_TWIN(fn, twin)` in `fntwins.h`: a function, its twin; the kind of a twin is its own type, and a twin of a type with no kind in `PS1_FN_KIND_LIST` is a compile error).
- `PS1_FN(T, v)` is `pc_ps1_fn_as(v, PS1_FN_KIND(T))` (`include/ps1ptr.h`): the kind of a call type is 1 for `void(StgRec *)`, 2 for `void(s32 *)` and 0 for any other type (decided at compile time by
  `_Generic` on `(T *)0`; `struct StgRec` is the tag of `StgRec`). `pc_ps1_fn_as` (`src/pc/runtime/r4.c`) is `pc_ps1_fn`, then, for a kind other than 0, the installed twin of that function for that
  kind, if there is one; with no twins installed (`pc_r4_install_twins`, which `pc_game`'s `main` calls after the R4 tables) or no twin for the pair it is `pc_ps1_fn`. The cost is a scan of two entries on
  the calls of those two types. The PS1 `PS1_FN` is unchanged (`((T *)(v))`, `make check`).
- `tools/pc/pc_check.py`'s parse pass reads C99 only, so it preprocesses with `-DPS1_NO_GENERIC` (kind 0); its compile pass has the real macro.
- `tools/tablecheck.py` preprocesses `fntwins.c` for the PC and reads the entries of the `pc_fn_twins` initializer (a comment, a disabled `#if` branch or a registration elsewhere counts for nothing) and the twins' parameter types; a twin counts only if its type has a kind in `PS1_FN_KIND_LIST` (`include/ps1ptr.h`, preprocessed too: the one list `PS1_FN_KIND_OF` is built from), and only a `PS1_FN` call is excused (`-DTABLECHECK` makes `PS1_FN` a visible `ps1_fn_mark` cast in the parse; a plain cast or a declared pointer element does not select a twin; the mark is tagged with the `PS1_FN` type and travels with the address through a local's initializer or assignment, each resolved word keeping the type of the `PS1_FN` that produced it, which must equal the call type: a word reached by a plain cast on another path stays a finding): a main function reached by a `PS1_FN` call of a type that one of its twins has is not a finding (the 57
  findings of the title-typed definition are gone; every other finding is unchanged, and a new dispatcher type that reaches the filler is a finding again until it has a twin).
- Test: `src/pc/functest/fntwins.c` (`pc_functest`, name `fntwins`): a private R4 table with the filler's address and the real twins installed; each of the three types gets its own function and the call runs
  (the argument is a null pointer: nothing is read), another type (`void(u8 *)`) and another address get the table's function, no twins installed gives the table's function for every type, the types of
  the three definitions are the types of `TitleFn`, `StgFn` and `void(s32 *)`.

**Why this and not the others.** A dispatcher-side guard (`PC_HOOK` skipping the call when the target is the filler) would edit 18 overlay dispatchers (several are being converted in parallel) and
a PC-side `if` in each; a per-overlay twin table in the overlay's R4 table cannot work, because `pc_ps1_fn` does not know the caller and two overlays of different types are loaded at once (a stage and a
SHL); a tablecheck exception without twins would leave the PC calling the title definition through the other types, which is the undefined call the tool exists to remove. The kinds are the call types of
`StgRec` and `s32`; a function that needs a twin for another type adds an entry to `PS1_FN_KIND_LIST`, a definition and a line in `fntwins.c`.

A twin can also be of an **overlay** function: `st11:Stg_spawn_clozer_entry_flag_records` (`src/ovl/st11/area_spawns_and_near_actors.c`) returns `s32` (the matching body; as `void` it differs by 2 lines) and is reached through `D_80109944`, called as `StgFn`. `fntwins.c` declares its prefixed symbol `st11__Stg_spawn_clozer_entry_flag_records` (the name `ovl_link.py` gives it; the runtime is linked with every overlay), defines `func_80100578_stg(StgRec *)` that calls it and drops the result, and registers `PS1_FN_TWIN(st11__Stg_spawn_clozer_entry_flag_records, func_80100578_stg)`. `pc_ps1_fn_as` compares the entry with the function the R4 table of the loaded overlay answers with, so the twin is chosen only while st11 is loaded at that address. `tools/tablecheck.py` excuses a `PS1_FN` call of that type for an overlay function by the `<id>__` name of the unit it checks. Test: the `fntwins` functest.

### Overlays

[S] All 44 overlays are linked into `pc_game` (M7 task 14, D-M7 item 2); no code is loaded into a window. What exists:

- **Build** (`tools/pc/configure_pc.py`, `tools/pc/ovl_link.py`). `split_overlays` separates `src/ovl/<id>/...` from main's sources: main's go into
  `libgame.a`, each overlay is one object `build/pc/ovl/<id>.o`, in `libpcovl.a`. `ovl_link.py` runs `ld -r` over the overlay's objects, then
  `objcopy --redefine-syms` prefixes every global the objects define and every undefined reference to a function of the overlay's own ELF
  (`build/us/ovl/<id>.elf`: the function is still asm, and the closure's stub carries the prefixed name) as `<id>__NAME`. Every other undefined symbol
  (main's functions, the runtime, libc) and every overlay *data* symbol stays as it is. No source change, no `-D` renaming. A name that already
  carries the prefix, or an id that is not `stNN`/`shl_NN`/`support`, is exit 1.
- **Data** is in `ps1ram`, not in a native copy: `gen_syms.py --overlay-elf` (repeatable; the 44 overlay ELFs) adds the data symbols the main ELF does not have
  (`St01_pool_20_handler_rows`, ...) to `syms.ld` by the same four rules, unprefixed. The 2,947 names defined by more than one overlay are all at one address each;
  a name at two addresses is an error. An overlay's data symbol is therefore the same name, at the same `ps1ram` offset, whichever overlay is loaded,
  as on the PS1.
- **The closure** (`closure.py`, `--ovl-elf-dir`, default `ovl/` next to `--elf`). Per overlay: every function of its ELF is a game function; one that the
  prefixed object defines is C and a root of the walk (with what it reaches), one it does not is a stub named by the prefixed symbol, whose message names the
  overlay (`pc_missing_func: st01:func_80100030 (0x80100030, N bytes asm)`). The stubs follow main's in `pc_missing_funcs`. A function whose source tier
  disagrees with the object (C in the source and not defined, or the reverse) is an error, as in main. A reference from main, or from another overlay,
  to `<id>__NAME` is an error; an overlay's reference to a function of main is main's own. Two overlays at one window with one id, or an id of 0, are errors.
  `r4_ovl.c` holds, per overlay, a `Ps1FnTable` of its functions at their window addresses (names `st01:func_80100030`) and `pc_r4_ovl`, the
  windows (`[base, next base)`, the last to the end of RAM) with their overlays and ids; `closure.json` has an `overlays` object (window, id, counts, one
  line per function). `--report` prints, per rung, the overlay functions entered per overlay as C / stubs (the coverage JSON holds bare names, and the
  windows overlap, so a name shared with another overlay is credited to every overlay of the rung that has it; a note says when the counts differ from the
  coverage run's).
- **Which overlay is loaded** is read at the call: the u32 at the window's first address in `ps1ram`. A stage or SHL chunk's payload starts with its id (a data
  word: 0x14 for st01, 0x13 for st00, 0x05.. for the SHL overlays; `include/memmap.h`, `PS1_STAGE_WINDOW`), SUPPORT's first word is an address inside its own
  window (it has no other occupant). `closure.py` takes each id from the first word of `build/us/ovl/<id>.bin` and checks that the ids of one window are
  distinct. Why this and not a loader-recorded id: the chunk loader copies the chunk verbatim, and the word is what the game itself and the Redux probes
  (`redux_ramhash`, `redux_fncov`) already read as "the window"; it identifies which chunk's bytes are resident, needs no second state to keep in step with the
  bytes. **What it does not do**: the first word is the only thing read, so it neither proves that a load has completed nor detects stale contents. A window
  still holding the previous chunk's id after an unload is indistinguishable from a loaded overlay, and a chunk whose first word has arrived but whose
  remaining bytes have not selects its native code at once. Window 0 (nothing ever loaded) and a word that is no overlay's id are the only states that abort.
  [A] The dispatch assumes the game calls into a window only after the load of the chunk there has completed, which is the game's own invariant on the PS1
  (the code it calls is those bytes); it is not checked here, and nothing in the tree supports a stronger statement. Stale or partial-load rejection would
  need the loader to register and invalidate windows (a lifecycle record kept in step with the loads); that is not implemented.
- **`pc_ps1_fn(addr)`** for an address from `PS1_OVL_WINDOW_FIRST` up, after the main table misses: no overlay tables installed (`pc_r4_install_overlays`
  not called), an address in none of the windows, a window whose first word is 0 ("nothing loaded"), a word that is no overlay's id (the message names the id), or an
  address that is not a function entry of the loaded overlay (names the overlay, the id, the nearest names) are aborts. `pc_ps1_fn_addr(fn)` also searches the
  overlays' tables: a prefixed definition is its overlay's own, so the pointer says which overlay it is, loaded or not. `pc_r4_name` and `pc_r4_host_name` know
  the overlay tables too. `pc_game` installs them after the main table; the programs that do not keep the old behaviour.
- **Tests**: `tests/test_ovl_link.py`, `tests/test_closure.py` (prefixing, tables, stubs, errors, report; the stub's stop line), `tests/test_configure_pc.py`,
  `tests/test_gen_syms.py`; the lookup itself in `pc_selftest` (`test_overlays`: a synthetic main table and two windows, two overlays sharing an address, no table / nothing
  loaded / unknown id / hit / not an entry / reverse / SUPPORT's address-valued id).

[M] Today (`closure.json`): 1,147 game functions of main, 402 C (156 FUNCTIONAL) and 745 stubs, 64 of them referenced by C code; 7 library stubs; the R4 table has 1,251
entries (402 C, 745 stubs, 104 HLE'd library functions) and 434 library names. The 44 overlays have 8,832 game functions: 1,061 C (5 FUNCTIONAL) and 7,771 stubs, 143 of them
referenced by C code (st01: 20 functions, 14 C and 6 stubs; the 14 the title rung enters are all C). The title rung enters 14 st01 functions, all C; the stage rung 45 of st00
(1 C, 44 stubs) and the same 14 of st01.

