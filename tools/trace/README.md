# Loader trace (headless capture + GUI area-marking, M1 #6 phases A and B)

`tools/trace/loader.lua` is a PCSX-Redux Lua logger for the file loader, the archive chunk walker
and overlay first-exec (docs/boot-flow.md secs 3-6), plus (phase B) a small in-emulator window for
marking which real-world area you're in as you play. It runs identically headless (phase A, below)
or in the GUI while the user plays (phase B, below) -- nothing in it assumes headless-only state.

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

## Playing with the marker (phase B)

This runs the same script in the interactive GUI, with an extra small window for marking which
real-world area you're in as you play. From the repo root, with `make redux` already built and
`make extract` already run:

```
mkdir -p build/trace
env MML_TRACE_LOG=build/trace/play-$(date +%Y%m%d-%H%M).log \
MML_TRACE_MAX_FRAMES=0 \
bin/pcsx-redux/pcsx-redux -interpreter -debugger -iso disks/us/MML.cue -run \
  -dofile tools/trace/loader.lua
```

This is the headless command above with three changes:
- No `-no-ui` (or `-lua_stdout`, which only matters headless) or `timeout` wrapper -- you're driving
  the GUI yourself, and you decide when the session ends by closing the emulator window.
  `-interpreter -debugger -iso ... -run -dofile ...` stay exactly the same, and are applied the same
  way regardless of `-no-ui` (`main/main.cc:263` only picks which UI object to construct; the
  `-dofile`/`-debugger`/`-run` handling a few lines later, `main/main.cc:462-479`, is shared code
  that runs identically either way).
- `MML_TRACE_MAX_FRAMES=0` means unlimited: the script never calls `PCSX.quit` on its own, so a long
  play session isn't cut off partway through.
- A timestamped log path (`build/trace/play-<date>-<time>.log`) instead of the fixed headless one:
  the script opens its log with `io.open(..., "w")`, which truncates, so reusing the same path across
  sessions would silently overwrite an earlier hour of play.

Once the emulator window is open, a second small "MML trace marker" window appears (drawn by the
script's own `DrawImguiFrame`, which Redux calls every GUI frame). It has a text box for the area
name, current frame count and log path, and the last few marks written. **Whenever you arrive in a
new area** (after its load has visibly finished), type a name you'll recognize later -- for example
`Apple Market` or `Cardon Forest` -- and either press Enter or click **Mark**.

Loading a save state is fine, and is logged (`savestate_loaded`) so the report knows RAM changed
under it -- but a mark placed right after loading a state won't credit any unit: the load clears
every window's "currently resident unit" back to unknown (`tools/trace_report.py`), and residency
stays unknown until the next real overlay load plus its first-exec. So after loading a state, go
through a door or area change before marking -- or just avoid save states in a marking session.

`MML_TRACE_LOG` defaults to `build/trace/loader.log` (see above) if you don't set it, and the script
opens its log with `io.open(..., "w")`, which truncates -- so a headless capture run later, without
`MML_TRACE_LOG` set, silently overwrites a play session left at the default path. Always set
`MML_TRACE_LOG` explicitly (as the phase B command above does) and copy a log you want to keep out of
`build/trace/loader.log` before running anything else there.

When you're done, close the emulator, then read the log the same way as a headless capture (see
below), with `--marks` (or no flags, which prints everything) to see the area marks and which unit
was resident in each overlay window at that point.

## Reading the log

```
.venv/bin/python tools/trace_report.py build/trace/loader.log
```

Prints, in order: file requests (index/lba/name resolved via `extract/us/disc.xml`, gitignored,
read at runtime), overlay loads with their matched unit (`config/overlays.us.yaml`) and first-exec
evidence, flush/teardown events, then (phase B, empty for a plain headless capture) the area marks
and a stage-unit -> area-name summary (the raw input for `docs/stages.md`, produced separately). See
`tools/trace_report.py --help` for the flag that prints just one section at a time.
