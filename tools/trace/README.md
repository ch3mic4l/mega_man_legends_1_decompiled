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

## Hover (manual position control, for the 14 warp-fall units)

A per-destination spawn table for the stage warp above was investigated and found infeasible (spawn
positions come from dozens of bespoke per-transition handlers, not one shared table) -- so 14 of the
25 warp targets (st07, st0b, st0f, st13-st18, st1a-st1e) currently land you falling with nothing
nameable nearby. The same "MML trace marker" window's **Hover** section is the fallback: manual
control of the player's own position, so you can freeze the fall and nudge yourself to somewhere
recognisable instead.

This writes exactly the twelve fields the game's own door-spawn function (0x80015EE8) writes: three
axes, each with a "current" 16-bit position and its own 16.16 fixed-point counterpart, **and** a
second, identical "previous-frame" pair per axis -- the game's own idle-detection code (found while
tracing that function) compares "current" against "previous-frame" to decide whether the player has
moved, so hover has to keep both in lock-step every tick or the game would perceive constant motion
even while frozen.

1. Tick **Freeze fall** to turn hover on. It captures the player's current position the instant you
   tick it, then re-writes that exact position back into Player_work on every single ROCK_NEO vsync
   tick from then on -- so anything else that would have moved you (gravity, a collision push, walking
   input) gets overwritten again at the very next tick.
2. Set **Nudge step** (defaults to 64) and use the direction buttons to move the held position while
   frozen; each press writes immediately, with no need to wait for the next tick. Buttons do nothing
   while **Freeze fall** is off.
3. **Up**/**Down** are labeled `(-Y, unconfirmed)`/`(+Y, unconfirmed)`: PS1 games conventionally use
   -Y as up, but this hasn't been confirmed against a real observed fall. Two different headless warp
   landings were tried across two rounds of this task (`MML_TRACE_WARP=13:00`, then `07:00` this
   round) and BOTH show y never moving at all across thousands of sampled frames, hover on or off, so
   there was nothing to check the sign against either time -- a completely uncontrolled headless run
   (no simulated player input at all) may simply never give this game's own physics/control code a
   reason to run. Watch the live "Player_work live" readout below the buttons while hover is off, in a
   real play session, to confirm which way is actually down, and treat the labels as a guess until then.
4. No separate vertical-velocity/gravity field is zeroed. One was looked for near the position fields
   and none could be justified from the disassembly (only direct position-delta writes from movement
   code were found, not a distinct accumulator), and the same headless probes above showed no motion at
   all to fight against regardless of hover state -- so there's no evidence either that such a field
   exists here or that it doesn't; it's simply unconfirmed, not ruled out.
5. Tick **Freeze fall** off to release control; the position stays wherever you last left it and the
   game resumes moving it normally. Hover also turns itself off automatically (logged, like the warp's
   own invalidation) on a reset, a save-state load, an exe switch, or the very next stage entry -- the
   same moments that already cancel an armed-but-unfired warp, since a frozen position surviving one of
   those would otherwise keep pinning you somewhere that no longer makes sense.

Headless, `MML_TRACE_HOVER=1` turns hover on without the GUI. With no `MML_TRACE_WARP` set, it arms on
the first ROCK_NEO vsync tick (not at script load like `MML_TRACE_WARP`, since hover needs a real
current position to capture, which only exists once ROCK_NEO's own code is running). Paired with
`MML_TRACE_WARP`, it instead waits for the tick right *after* that warp's own landing is recorded:
arming any earlier was tried first and found to be a real bug -- point 5 above means the landing's own
stage entry cancels hover again a few hundred frames later regardless of when it was armed, so arming
before the landing just means it gets silently switched off again right as you arrive, never actually
covering the fall it was meant to freeze.

**Verified against real emulator RAM, headless (`MML_TRACE_WARP=13:00 MML_TRACE_HOVER=1`):** activation
timing only -- hover correctly waits for the landing (confirmed both is not on before it and is on
immediately after), then keeps writing its captured value into Player_work's y every sampled tick from
landing through the run's end (over 700 real ticks, well past the ~120 the task asked for). **Not
verified: holding against real motion, resumed motion after release, and the up-direction sign.** y was
already sitting at a constant, unmoving value for hundreds of ticks *before* hover ever armed too, so
there was nothing moving for the freeze to hold against -- writing the same already-static value back
every tick is not evidence the freeze holds against a real fall -- and releasing afterwards showed no
change either. This round tried a second, different warp target (`07:00`, also headless, no hover
this time, sampling y continuously from boot through well past its own landing) specifically to see if
a different destination would show real motion where the first one didn't -- it also stayed constant
at every sampled tick, boot through landing through the rest of the run. Both attempts used a
completely uncontrolled headless run with no simulated player input, so this may simply be a property
of running the game with no input at all (the game's own physics/control code may not act on the
player entity until it has real controller state to read), not something specific to either target.
No headless state tried so far hands the player real movement/physics, so both the freeze-against-a-
real-fall and the up-direction sign remain genuinely unverified. A real play session -- watching the
live "Player_work live" readout while actually falling, with hover on and then off -- is needed to
observe either.

**Verified against real mock RAM (`tests/test_loader_lua_runtime.py`), the toggle/nudge/write-gating/
auto-off state machine itself:** turning hover on captures and immediately writes all twelve fields; a
vsync tick re-pins them over an outside write while on; nothing is written while off, even across a
vsync tick or a nudge-button press; nudges (including wraparound and a non-numeric step falling back to
the default) write immediately; hover turns itself off, logged with the right reason, on each of the
four invalidation triggers; (the bug above) hover armed via `MML_TRACE_HOVER` alongside
`MML_TRACE_WARP` waits for the landing rather than arming too early; and activation itself refuses with
a visible status and a logged error, then retries successfully once fixed, if the extracted EXE its
own auto-off depends on is missing, unreadable or too short. **Not verified:** the up/down sign,
and whether any vertical-velocity field needs zeroing (points 3 and 4 above) -- both need a real play
session where the player actually falls.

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
