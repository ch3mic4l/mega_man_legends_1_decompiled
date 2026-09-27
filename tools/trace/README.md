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

## Stage warp (naming the 25 unvisited stage units)

The same "MML trace marker" window (phase B) also has a **Stage warp** section, for reaching a stage
unit you can't get to normally so you can place a mark there. It's a one-shot substitution of a
door's destination, not a teleport: **you still have to walk through an actual door or event trigger
in-game** for it to fire.

**Verification status (task warp r3): a real substitution has now been observed, headless, at boot.**
r1/r2 hooked the wrong address (a *pending*-byte commit site, 0x8005FD38, that a real play session
showed normal doors never go through -- three armed warps, three real doors walked through, zero
`warp_fired` lines) and so never actually verified a substitution landing. r3 moved the hook to the
stage-entry function's own entry point (0x8001F23C), the one place both of its two known callers --
the real door path and the old pending-commit path -- provably converge (confirmed by a whole-`.text`
scan for its exact `jal` encoding: exactly two call sites in the whole executable). A headless run with
`MML_TRACE_WARP=05:00` (below) now shows `warp_armed`, then `warp_fired` (`orig_stage=0x01`, the
game's real boot destination, substituted for `0x05`), then `stage_entry_hook s1=5` -- the substitution
landing and the very next stage-entry recording the warped-to unit, not the original one. This confirms
the mechanism itself; a real in-game door, and the resulting mark attribution via
`tools/trace_report.py --warp`/`--marks`, are still worth confirming in your own play session, but the
core substitution is no longer just a static claim.

**One caveat this doesn't fix:** the real door path calls a separate function (spawn-position setup,
keyed to the door's own real destination) BEFORE it reaches the hook above, and this substitution
happens after that call. So a warp is expected to land you in the right STAGE/AREA, but not necessarily
at any sensible spawn point within it -- you may appear off the map, inside geometry, or somewhere with
no clear way back to a working door. Save state first (see below) and treat an odd spawn as expected,
not a bug.

1. Type a stage (hex, `00`-`1e`) and an area (hex, `00`-`7f` -- the byte is read back signed, so
   `80`-`ff` would round-trip as negative; anything outside either range is rejected outright, never
   silently truncated) into the two boxes. The line below them shows that stage's valid area range,
   read live from the game's own per-stage table -- advisory only (the game's own semantics for that
   table weren't fully confirmed, including whether an out-of-range area could make the stage-entry
   function index past that stage's own per-area table), so a range that looks wrong is itself a
   useful data point, not necessarily your mistake. The area box defaults to `00` for exactly this
   reason.
2. Click **Arm warp**. The status line reads `armed stNN:aa`, or `error: <reason>` if the input was
   rejected (nothing is armed in that case).
3. Walk through *any* door or area-transition trigger currently reachable in-game. The very next
   stage/area commit -- whatever the door would normally have sent you to -- is replaced with the armed
   stage/area instead, and the warp disarms itself (one-shot): the status line reads `fired ->
   stNN:aa at frame F`. Everything else about that transition (loading screens, task bookkeeping, the
   stage-entry hook this script already tracks) runs exactly as it would for the door's real
   destination, so overlay-load/first-exec tracking keeps working and a mark placed afterwards is
   credited to the warped-to unit, not the door's original one -- except your actual spawn position
   within that unit, see the caveat above.
4. Place a normal mark once you land, then check `tools/trace_report.py`'s `--warp` and `--marks`
   sections against what actually happened.
5. If you click **Cancel** instead (or never walk through a door), nothing is written and the status
   returns to idle -- arming by itself touches no emulator RAM.

**Save your state before warping.** An out-of-order stage may not have its prerequisites set (a key
item, a completed earlier stage, an NPC flag) and can behave oddly -- read as though you'd
sequence-broken into it, which for a game like this can mean a softlock, a crash, or just a visibly
broken room. If that happens, reload the state rather than trying to play out of it.

A save-state load (or a reset) automatically cancels an armed-but-unfired warp -- the same reasoning
as the residency-reset caveat above: this script's warp state is plain Lua state that a RAM swap
doesn't touch, so an armed warp surviving a load could otherwise fire on whatever the reloaded state
happens to do next, nowhere near the door you actually meant. Re-arm after loading if you still want
it.

Headless (phase A), `MML_TRACE_WARP=SS:AA` (e.g. `MML_TRACE_WARP=05:00`) arms the same warp at script
load, before any door can be walked through, so a boot/demo sequence's own first stage transition can
serve as the door with no GUI or player input needed -- confirmed above: the boot sequence's own
transition into its real first stage goes through the door path this hook now catches (one of its two
known callers), so the substitution fires reliably on a fresh boot. This makes `MML_TRACE_WARP` usable
as a real headless regression check for the warp mechanism itself, not just its arming step -- see
`tools/trace_report.py`'s `--warp` section in the log to check what actually happened in any run of
your own.

## Reading the log

```
.venv/bin/python tools/trace_report.py build/trace/loader.log
```

Prints, in order: file requests (index/lba/name resolved via `extract/us/disc.xml`, gitignored,
read at runtime), overlay loads with their matched unit (`config/overlays.us.yaml`) and first-exec
evidence, flush/teardown events, stage-warp arm/cancel/fire/error events (empty unless you used the
stage warp above), then (phase B, empty for a plain headless capture) the area marks -- annotated
"(reached by warp)" when the mark's stage entry was a warp substitution rather than a real door --
and a stage-unit -> area-name summary (the raw input for `docs/stages.md`, produced separately). See
`tools/trace_report.py --help` for the flag that prints just one section at a time.
