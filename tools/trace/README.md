# Loader trace (headless, M1 #6 phase A)

`tools/trace/loader.lua` is a PCSX-Redux Lua logger for the file loader, the archive chunk walker
and overlay first-exec (docs/boot-flow.md secs 3-6). It is written to run identically headless
(this task) or in the GUI while the user plays (a later phase-B task) -- nothing in it assumes
headless-only state.

## Running headless

From the repo root, with `make redux` already built and `make extract` already run:

```
mkdir -p build/trace
timeout 600 env MML_TRACE_LOG=build/trace/loader.log \
MML_TRACE_MAX_FRAMES=3000 \
bin/pcsx-redux/pcsx-redux -no-ui -lua_stdout -interpreter -debugger -iso disks/us/MML.cue -run \
  -dofile tools/trace/loader.lua
```

- `-interpreter` is required: the default dynarec hangs on LOGO's `CAPCOM20.STR` movie
  (docs/emulator.md, "Known issues").
- `-debugger` is required: PCSX-Redux only calls into its debug/breakpoint machinery
  (`Debug::process`/`checkBP`, the mechanism Lua `PCSX.addBreakpoint` relies on) when the
  `DebugSettings::Debug` emulator setting is on (`InterpretedCPU::execBlock<debug,trace>()`,
  `src/core/psxinterpreter.cc`, gated behind `if constexpr (debug)`). That setting defaults to
  `false` (`Setting<bool, TYPESTRING("Debug")>`, no explicit default, `core/psxemulator.h:108`) and
  is normally flipped by a GUI checkbox; `-debugger` is the existing CLI flag that sets it
  (`main/main.cc:290-292`), applied inside `applyArguments`, which runs identically under `-no-ui`
  (TUI) and the GUI (`main/textui.cc`'s `TUI::init`). Without `-debugger` every breakpoint in
  `loader.lua` silently never fires and the log stays empty, with no error from Lua or the emulator.
- `-no-ui -lua_stdout` runs headless and prints Lua `print()`/log messages to stdout.
- `-run` starts emulation immediately instead of waiting at a paused state.
- The script quits itself (`PCSX.quit(0)`) once `MML_TRACE_MAX_FRAMES` real-vblank ticks have been
  seen (default 3000). There is no in-script cycle backstop beyond that: an earlier revision tried
  one via `PCSX.nextTick`, but Redux's own `UI::tick()` (`bin/pcsx-redux/src/core/ui.cc`) invokes
  `AfterPollingCleanup` and then clears it in that same call, so a callback re-registering itself
  from inside its own body is erased before it can ever run a second time -- it only ever fires
  once, not recurring, so it could never actually guard against a stuck/looping guest. Removed
  rather than hardened (review r2 #2): **the shell `timeout` wrapping the command above is the only
  backstop against a guest that never reaches `MAX_FRAMES` at all** (e.g. a stall before
  `exe_switch`), and it also covers PCSX-Redux itself hanging (its own event loop, a Lua error
  mid-callback, etc.), which an in-guest-cycle backstop never could anyway.
- `MML_TRACE_LOG` (default `build/trace/loader.log`) and `MML_TRACE_MAX_FRAMES` (default `3000`) are
  both optional; the script creates the log directory itself if missing.
- The log path must stay under a gitignored directory (`build/` is gitignored repo-wide) or the
  session scratchpad -- never a tracked path (CLAUDE.md's golden rule 1: never commit game data, and
  this log can quote in-game path strings).

## Reading the log

```
.venv/bin/python tools/trace_report.py build/trace/loader.log
```

Prints, in order: file requests (index/lba/name resolved via `extract/us/disc.xml`, gitignored,
read at runtime), overlay loads with their matched unit (`config/overlays.us.yaml`) and first-exec
evidence, then flush/teardown events. See `tools/trace_report.py --help` for output-section flags.
