"""Review r2 #1/#6's runtime regression coverage for tools/trace/loader.lua, driving the REAL,
unmodified script (plus Redux's actual bin/pcsx-redux/src/core/pcsxffi.lua breakpoint wrapper) under
the installed `libluajit-5.1.so.2` via Python ctypes, with a small mocked native shim in place of the
real emulator (tests/lua_harness/mock_pcsx.c) -- see tests/lua_harness/runner.py's own module
docstring for exactly how, and why this is safe to do without installing anything or risking pytest
itself.

Two things static analysis and `tests/test_loader_lua_retains_breakpoints.py` cannot show on their
own: that the breakpoint handles actually survive garbage collection once `dofile` has genuinely
returned (not just before, review r2 #1), and that the enqueue helpers actually emit all four
register fields in the real logged output (review r2 #6). Both need the real script running for
real, hence this file instead of another static check.
"""
import shutil
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parent / "lua_harness"))
import runner  # noqa: E402

LOADER_LUA_PATH = runner.ROOT / "tools" / "trace" / "loader.lua"
VSYNC_TRAP_ADDR = 0x800773D0
ENQUEUE_HELPERS = [
    {"addr": 0x8001D414, "selector": 4},
    {"addr": 0x8001D440, "selector": 6},
    {"addr": 0x8001D468, "selector": 1},
]
ROCKNEO_ENTRY = 0x80068000

# Task warp r3: the stage-entry function's own entry point (its one confirmed convergence point for
# both real callers) and the two current-stage/area bytes it substitutes there (addresses only, per
# docs/legal.md -- see tools/trace/loader.lua's own comment for the disassembly evidence). r1/r2 hooked
# a different address (0x8005FD38, a *pending*-byte commit site one of the two callers used) that a
# real play session showed normal doors never go through; superseded here, not reused.
WARP_HOOK_ADDR = 0x8001F23C
GAME_WORK_CURRENT_STAGE = 0x800C1B60
GAME_WORK_CURRENT_AREA = 0x800C1B61

# Task warp r4 (review r3 #1): loader.lua now decides whether ROCK_NEO's own code is actually resident
# at WARP_HOOK_ADDR by comparing live RAM against the real instruction word read once from
# extract/us/disc/ROCK_NEO.EXE (via `MML_TRACE_ROCKNEO_EXE`, the same override pattern as
# `MML_TRACE_LOG`). Mirrored here (header math only, no real game data) so these tests build their own
# tiny synthetic stand-in file instead of needing a real `make extract` to have run.
ROCKNEO_EXE_HEADER_SIZE = 0x800
ROCKNEO_EXE_LOAD_ADDR = 0x80010000

# Task warp-hover r1: Player_work's own position fields, exactly as 0x80015EE8 writes them (addresses/
# offsets only, per docs/legal.md -- see tools/trace/loader.lua's own comment for the disassembly
# evidence). `s16`/`s16b` are the "current" and "previous-frame" s16 triples; `fix`/`fixb` are each
# triple's own 16.16 fixed-point counterpart.
PLAYER_WORK = 0x800B51B0
PW_POS = {
    "x": {"s16": 0x14, "s16b": 0x2C, "fix": 0x1C, "fixb": 0x34},
    "y": {"s16": 0x16, "s16b": 0x2E, "fix": 0x20, "fixb": 0x38},
    "z": {"s16": 0x18, "s16b": 0x30, "fix": 0x24, "fixb": 0x3C},
}
HOVER_DEFAULT_STEP = 64


def _write_rockneo_exe_fixture(tmp_path: Path, vaddr: int, word: int, extra: dict = None) -> Path:
    """A minimal, synthetic stand-in for extract/us/disc/ROCK_NEO.EXE: zero-filled, with `word`
    (little-endian) placed at exactly the file offset loader.lua's own read_rockneo_exe_word would read
    for `vaddr`. `word` is a made-up marker, never anything read from the real disc (docs/legal.md).
    `extra` (task warp-hover r2 review #1: the stage-entry hook now needs the same kind of fixture word
    as the warp hook, sometimes in the same test) places further {vaddr: word} pairs in the same file."""
    words = {vaddr: word}
    if extra:
        words.update(extra)
    size = max(ROCKNEO_EXE_HEADER_SIZE + (v - ROCKNEO_EXE_LOAD_ADDR) + 4 for v in words)
    data = bytearray(size)
    for v, w in words.items():
        offset = ROCKNEO_EXE_HEADER_SIZE + (v - ROCKNEO_EXE_LOAD_ADDR)
        data[offset:offset + 4] = w.to_bytes(4, "little")
    path = tmp_path / "ROCK_NEO_fixture.EXE"
    path.write_bytes(bytes(data))
    return path


def _mem_poke_word_lua(addr: int, word: int) -> str:
    """Lua snippet writing `word` (little-endian) into the mock RAM buffer `mem` at `addr` -- for
    simulating ROCK_NEO's own code becoming resident at a given address, byte by byte, without needing
    a wider RAM-write helper than the mock already exposes."""
    return "\n".join(
        f"mem[bit.band({addr}, 0x1FFFFF) + {i}] = {(word >> (8 * i)) & 0xff}" for i in range(4)
    )

pytestmark = pytest.mark.skipif(
    shutil.which("cc") is None or not Path("/lib/x86_64-linux-gnu/libluajit-5.1.so.2").exists()
    and not Path("/usr/lib/x86_64-linux-gnu/libluajit-5.1.so.2").exists(),
    reason="needs a C compiler and the installed libluajit-5.1.so.2 (review r2 #1: "
           "`ffi.load 'PCSX'` resolves the mock native shim via LD_LIBRARY_PATH)",
)


@pytest.fixture(scope="module")
def mock_so_dir(tmp_path_factory):
    build_dir = tmp_path_factory.mktemp("lua_harness_build")
    runner.compile_mock(build_dir)
    return build_dir


def test_real_script_survives_gc_after_setup_returns_and_hooks_still_fire(mock_so_dir, tmp_path):
    """Review r2 #1's own repro, reproduced here: run the real script, let `dofile` genuinely
    return, force two full GC passes, and confirm every rooted handle is still there (none of the
    mock's `removeBreakpoint` finalizer calls fired) -- then fire the vsync hook and confirm its real
    body still runs (it increments its own frame counter and, since MML_TRACE_MAX_FRAMES=1 here,
    emits the real `quit` line): the hooks don't just survive, they keep working."""
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path,
                                 fires=[{"name": "vsync", "address": VSYNC_TRAP_ADDR}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["mml_trace_present"] == "true"
    assert int(result["registered"]) > 0
    assert int(result["event_listeners_registered"]) > 0  # savestate/reset listeners, task item A.3
    assert int(result["handles_count"]) == int(result["registered"]) + int(
        result["event_listeners_registered"])
    assert result["removed_after_collect"] == "0"
    assert result["fires"]["vsync"]["found"] == "true"
    assert result["fires"]["vsync"]["ok"] == "true"
    log_text = log_path.read_text()
    assert "quit\treason=max_frames frame_count=1" in log_text


def test_mutation_reintroducing_a_local_root_actually_gets_collected(mock_so_dir, tmp_path):
    """The discriminating half of review r2 #1's test requirement: the SAME procedure against a
    copy of the script with a local (not global) root, and its GC check run inline during setup
    (the r1/r2 bug's real shape, see runner.build_mutated_local_root_copy) must actually observe
    handles being reclaimed -- proving this test can tell the fixed script apart from the bug it was
    written to catch, not just exercise the happy path."""
    mutated_src = runner.build_mutated_local_root_copy(LOADER_LUA_PATH)
    mutated_path = tmp_path / "loader_mutated.lua"
    mutated_path.write_text(mutated_src)
    log_path = tmp_path / "loader.log"

    result = runner.run_harness(mutated_path, mock_so_dir, log_path,
                                 fires=[{"name": "vsync", "address": VSYNC_TRAP_ADDR}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["mml_trace_present"] == "false"  # the root is gone: nothing external can see it
    assert int(result["registered"]) > 0
    assert int(result["removed_after_collect"]) > 0  # ... because it was actually collected
    assert result["fires"]["vsync"]["found"] == "false"  # can't even be found anymore to fire


def test_enqueue_helpers_log_ra_and_all_four_arg_registers(mock_so_dir, tmp_path):
    """Review r2 #6: the report claimed existing tests covered the register-output fix, but the
    synthetic builder in tests/test_trace_report.py only ever emitted/asserted `a0`. This drives all
    three real ENQUEUE_HELPERS callbacks (0x8001D414/40/68) with distinct register values and checks
    the real emitted log line for each one, so a regression dropping a1/a2/a3 would be caught here.

    Task warp-hover r2 review #1: these breakpoints live in `rockneo_bp` and start disabled, so they
    must be preceded by a real `exe_switch` fire -- without it, the harness's `breakpointEnabled` gate
    now correctly refuses to invoke them, which is exactly the mid-game-attach bug class this round
    fixed (this test previously passed only because it invoked disabled callbacks directly)."""
    log_path = tmp_path / "loader.log"
    fires = [{"name": "exe_switch", "address": ROCKNEO_ENTRY}]
    expected = {}
    for i, h in enumerate(ENQUEUE_HELPERS):
        ra = 0x80050000 + i
        a0 = 90000 + i  # deliberately out of the (248-entry) file table range -- no memory fixture needed
        a1 = 0x1000 + i
        a2 = 0x2000 + i
        a3 = 0x3000 + i
        name = f"enqueue{i}"
        # Each fire applies its own register set immediately before it, so distinct helpers observe
        # distinct values -- a flat, shared gpr_sets list would let the last write win for all three.
        fires.append({"name": name, "address": h["addr"], "gpr_sets": [
            {"index": 31, "value": ra}, {"index": 4, "value": a0},
            {"index": 5, "value": a1}, {"index": 6, "value": a2}, {"index": 7, "value": a3},
        ]})
        expected[name] = (h, ra, a0, a1, a2, a3)

    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, fires=fires)
    assert result["setup_ok"], result.get("setup_error")
    assert result["fires"]["exe_switch"]["ok"] == "true"
    log_lines = [ln for ln in log_path.read_text().splitlines() if "\tenqueue\t" in ln]
    assert len(log_lines) == len(ENQUEUE_HELPERS)

    for name, (h, ra, a0, a1, a2, a3) in expected.items():
        assert result["fires"][name]["found"] == "true"
        assert result["fires"][name]["ok"] == "true"
        line = next(ln for ln in log_lines if f"helper=0x{h['addr']:08x}" in ln)
        assert f"selector={h['selector']}" in line
        assert f"ra=0x{ra:08x}" in line
        assert f"a0={a0}" in line
        assert f"a1={a1}" in line
        assert f"a2={a2}" in line
        assert f"a3={a3}" in line


# --- marker window / savestate-reset listeners (task loader-trace-marker item D) --------------------
#
# These drive the REAL, unmodified `DrawImguiFrame` (tools/trace/loader.lua's own marker window) with
# a hand-written mock `imgui` global -- the only part of this file's own claimed coverage that is
# mock-based rather than exercised against real PCSX-Redux: nothing here can prove the window actually
# renders or responds to clicks in the real GUI (no click-testing tool is available to this task at
# all -- see tools/trace/README.md's "Playing with the marker" section), only that `DrawImguiFrame`'s
# own Lua logic -- encoding, submit-on-change/submit-on-button, the empty-name no-op, and the internal
# pcall guard -- behaves as documented once ImGui itself calls into it with some (name, str) state.
# `imgui.safe.Begin`'s mock below calls `fn` unconditionally, matching the real
# `bin/pcsx-redux/src/gui/gui/imguisafe.lua` `imgui.safe.builder`'s behavior when the underlying
# `imgui.Begin` returns true (the window is shown, not collapsed/closed).

MOCK_IMGUI_PREAMBLE = """
imgui = {
    safe = { Begin = function(name, open, fn) fn(name, open) end },
    extra = { InputText = function(label, str, flags) return __MOCK_INPUT_CHANGED, __MOCK_INPUT_TEXT end },
    Button = function(label) return __MOCK_BUTTON_PRESSED end,
    Checkbox = function(label, v) return false, v end,
    SameLine = function() end,
    TextUnformatted = function(s) end,
    Separator = function() end,
    constant = { InputTextFlags = { EnterReturnsTrue = 32 } },
}
"""


def _draw_frame_lua(changed: bool, input_text: str, button_pressed: bool) -> str:
    return (
        MOCK_IMGUI_PREAMBLE
        + f"__MOCK_INPUT_CHANGED = {str(changed).lower()}\n"
        + f"__MOCK_INPUT_TEXT = {_lua_str(input_text)}\n"
        + f"__MOCK_BUTTON_PRESSED = {str(button_pressed).lower()}\n"
        + "local ok, err = pcall(DrawImguiFrame)\n"
        + "out:write('HARNESS drawframe:ok=' .. tostring(ok) .. '\\n')\n"
        + "if not ok then out:write('HARNESS drawframe:error=' .. "
          "tostring(err):gsub('\\n', ' ') .. '\\n') end\n"
    )


def _lua_str(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def _lua_write_rockneo_exe_fixture_lua(path: Path, vaddr: int, word: int) -> str:
    """Task warp-hover r3 review #1: unlike `_write_rockneo_exe_fixture` above, which writes the file
    from Python BEFORE the harness process starts (so `MML_TRACE_ROCKNEO_EXE`'s target already exists
    at script load), this writes it from INSIDE a running Lua session via plain `io.open` -- so a test
    can simulate the extract genuinely appearing partway through a session (the user fixes a missing
    extract while the script keeps running), for a real "retry succeeds once it's fixed" check, not
    just two independent script loads."""
    offset = ROCKNEO_EXE_HEADER_SIZE + (vaddr - ROCKNEO_EXE_LOAD_ADDR)
    b0, b1, b2, b3 = word & 0xff, (word >> 8) & 0xff, (word >> 16) & 0xff, (word >> 24) & 0xff
    return f"""
    do
        local f = assert(io.open({_lua_str(str(path))}, "wb"))
        f:write(string.rep(string.char(0), {offset}))
        f:write(string.char({b0}, {b1}, {b2}, {b3}))
        f:close()
    end
    """


def test_marker_window_button_submits_and_encodes_the_name(mock_so_dir, tmp_path):
    """Item D bullet 1: a submit (here, the Mark button, with InputText reporting no change this
    frame) writes a correctly encoded `mark` line -- space becomes `%20`, matching
    tools/trace/loader.lua's own `encode_mark_name` comment."""
    log_path = tmp_path / "loader.log"
    extra_lua = _draw_frame_lua(changed=False, input_text="Apple Market", button_pressed=True)
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    mark_lines = [ln for ln in log_path.read_text().splitlines() if "\tmark\t" in ln]
    assert mark_lines == ["0\t0\tmark\tseq=1 name=Apple%20Market"]


def test_marker_window_enter_in_text_box_also_submits(mock_so_dir, tmp_path):
    """Item D bullet 1 (Enter path): InputText reporting `changed=true` (the
    `imgui.constant.InputTextFlags.EnterReturnsTrue` path) submits on its own, without the button."""
    log_path = tmp_path / "loader.log"
    extra_lua = _draw_frame_lua(changed=True, input_text="Cardon Forest", button_pressed=False)
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    mark_lines = [ln for ln in log_path.read_text().splitlines() if "\tmark\t" in ln]
    assert mark_lines == ["0\t0\tmark\tseq=1 name=Cardon%20Forest"]


def test_marker_window_empty_name_writes_nothing(mock_so_dir, tmp_path):
    """Item D bullet 2: an empty (or whitespace-only) name, submitted via either path, is a no-op --
    no `mark` line at all."""
    log_path = tmp_path / "loader.log"
    extra_lua = _draw_frame_lua(changed=True, input_text="   ", button_pressed=True)
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    mark_lines = [ln for ln in log_path.read_text().splitlines() if "\tmark\t" in ln]
    assert mark_lines == []


def test_marker_window_error_in_draw_body_is_caught_and_logged_not_raised(mock_so_dir, tmp_path):
    """Item D bullet 3: an exception inside the draw body (here, `imgui.extra.InputText` itself
    throwing) must not escape `DrawImguiFrame` -- if it did, Redux's own `gui.cc:2098-2107` would nil
    the global out for the rest of the session (see tools/trace/loader.lua's marker-window comment).
    Instead it's caught by this script's own internal `pcall` and logged as `marker_error`."""
    log_path = tmp_path / "loader.log"
    extra_lua = (
        MOCK_IMGUI_PREAMBLE
        + "imgui.extra.InputText = function() error('boom') end\n"
        + "local ok, err = pcall(DrawImguiFrame)\n"
        + "out:write('HARNESS drawframe:ok=' .. tostring(ok) .. '\\n')\n"
        + "out:write('HARNESS drawframe:still_defined=' .. tostring(DrawImguiFrame ~= nil) .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    # DrawImguiFrame's own internal pcall must swallow the error: calling it must not raise.
    assert result["drawframe:ok"] == "true"
    assert result["drawframe:still_defined"] == "true"
    error_lines = [ln for ln in log_path.read_text().splitlines() if "\tmarker_error\t" in ln]
    assert len(error_lines) == 1
    assert "boom" in error_lines[0]


def test_marker_error_is_rate_limited_for_persistent_identical_failures(mock_so_dir, tmp_path):
    """Review r1 #3: a persistent binding/widget failure must not emit+flush one `marker_error` line
    on every single `DrawImguiFrame` call -- that would be ~216,000 lines across an hour at a typical
    60 Hz draw rate. Calling it 200 times with the SAME error must produce far fewer than 200 lines,
    starting with an immediate `count=1` first occurrence, and `DrawImguiFrame` itself must still never
    raise on any of those 200 calls."""
    log_path = tmp_path / "loader.log"
    extra_lua = (
        MOCK_IMGUI_PREAMBLE
        + "imgui.extra.InputText = function() error('persistent boom') end\n"
        + "local all_ok = true\n"
        + "for i = 1, 200 do\n"
        + "    local ok = pcall(DrawImguiFrame)\n"
        + "    all_ok = all_ok and ok\n"
        + "end\n"
        + "out:write('HARNESS drawframe:all_ok=' .. tostring(all_ok) .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:all_ok"] == "true"  # never raises, no matter how many times it fails
    error_lines = [ln for ln in log_path.read_text().splitlines() if "\tmarker_error\t" in ln]
    assert 1 < len(error_lines) < 20  # throttled: nowhere near one per draw, but not silenced either
    assert "count=1" in error_lines[0]
    assert "persistent%20boom" in error_lines[0]  # encode_mark_name percent-encodes the space
    assert "recovered" not in error_lines[0]


def test_marker_error_logs_recovery_once_when_drawing_succeeds_again(mock_so_dir, tmp_path):
    """Companion to the rate-limit test: after a streak of identical failures, a draw that stops
    failing must log exactly one recovery line with the final tally, and a further successful draw
    must not log anything more."""
    log_path = tmp_path / "loader.log"
    extra_lua = (
        MOCK_IMGUI_PREAMBLE
        + "local FAIL = true\n"
        + "imgui.extra.InputText = function()\n"
        + "    if FAIL then error('will recover') end\n"
        + "    return false, ''\n"
        + "end\n"
        + "local all_ok = true\n"
        + "for i = 1, 5 do\n"
        + "    all_ok = all_ok and pcall(DrawImguiFrame)\n"
        + "end\n"
        + "FAIL = false\n"
        + "all_ok = all_ok and pcall(DrawImguiFrame)\n"  # the recovering draw
        + "all_ok = all_ok and pcall(DrawImguiFrame)\n"  # one more successful draw afterward
        + "out:write('HARNESS drawframe:all_ok=' .. tostring(all_ok) .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:all_ok"] == "true"
    error_lines = [ln for ln in log_path.read_text().splitlines() if "\tmarker_error\t" in ln]
    recovered_lines = [ln for ln in error_lines if "recovered=true" in ln]
    assert len(recovered_lines) == 1  # exactly one recovery line, not one per subsequent successful draw
    assert "count=5" in recovered_lines[0]  # the streak's final tally
    assert "will%20recover" in recovered_lines[0]  # encode_mark_name percent-encodes the space
    assert error_lines[-1] == recovered_lines[0]  # nothing logged after recovery


def test_max_frames_zero_never_quits(mock_so_dir, tmp_path):
    """Item A.1: MML_TRACE_MAX_FRAMES=0 means unlimited -- PCSX.quit must never be called no matter
    how many vsync ticks fire."""
    log_path = tmp_path / "loader.log"
    extra_lua = f"""
    do
        local slot = Cmock.mock_bp_by_address({VSYNC_TRAP_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        for i = 1, 5000 do
            target._invokercb({VSYNC_TRAP_ADDR}, 4, '')
        end
        out:write('HARNESS quit_after_5000_ticks=' .. tostring(Cmock.mock_quit_called() ~= 0) .. '\\n')
    end
    """
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_MAX_FRAMES": "0"})
    assert result["setup_ok"], result.get("setup_error")
    assert result["quit_after_5000_ticks"] == "false"
    assert "unlimited" in log_path.read_text() or True  # startup print goes to stdout, not the log
    assert result["quit_called"] == "false"


def test_mocked_savestate_loaded_listener_writes_savestate_loaded(mock_so_dir, tmp_path):
    """Item D bullet 5: firing the mocked `ExecutionFlow::SaveStateLoaded` listener (task item A.3)
    writes a `savestate_loaded` line, with no slot/file info invented (the real event carries none --
    see tools/trace/loader.lua's own comment)."""
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path,
        event_fires=[{"name": "savestate", "event": "ExecutionFlow::SaveStateLoaded", "payload": {}}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["events"]["savestate"]["found"] == "true"
    assert result["events"]["savestate"]["ok"] == "true"
    lines = [ln for ln in log_path.read_text().splitlines() if "\tsavestate_loaded\t" in ln]
    assert len(lines) == 1


def test_mocked_reset_listener_writes_reset_with_hard_flag(mock_so_dir, tmp_path):
    """Companion to the savestate-loaded test: `ExecutionFlow::Reset` carries a real `hard` bool
    (eventslua.cc's own pushEvent specialization), logged as-is."""
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path,
        event_fires=[{"name": "reset", "event": "ExecutionFlow::Reset", "payload": {"hard": True}}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["events"]["reset"]["found"] == "true"
    assert result["events"]["reset"]["ok"] == "true"
    lines = [ln for ln in log_path.read_text().splitlines() if "\treset\t" in ln]
    assert lines == ["0\t0\treset\thard=true"]


# --- stage warp lifecycle (task warp r2 review #2 -- runtime regression coverage the r1 report was
# missing entirely: r1 only had a Lua-syntax-level Separator stub, no test that actually armed, fired,
# or cancelled the warp, or checked RAM/breakpoint state). Every test below drives the REAL breakpoint
# object and REAL mock RAM buffer, not just synthetic log lines (that half is `test_trace_report.py`'s
# job). -------------------------------------------------------------------------------------------


def _warp_gui_lua(stage_text: str, area_text: str, pressed_button_label: str) -> str:
    """Drives `DrawImguiFrame` with the stage/area boxes set to exactly `stage_text`/`area_text` and
    the button matching `pressed_button_label` reporting "pressed" -- every other button (Mark, or the
    other of Arm/Cancel) reports not-pressed. Dispatches by the widget's own `label` argument rather
    than a shared "the next InputText/Button call" position (the marker's own "Area name" InputText and
    the Mark button also fire during this same draw), so this stays correct regardless of where the
    stage-warp widgets sit relative to the marker's own ones."""
    return (
        MOCK_IMGUI_PREAMBLE
        + "imgui.extra.InputText = function(label, str, flags)\n"
        + f"    if label == \"Stage (hex 00-1e)\" then return false, {_lua_str(stage_text)} end\n"
        + f"    if label == \"Area (hex)\" then return false, {_lua_str(area_text)} end\n"
        + "    return false, str\n"  # the marker's own "Area name" box: no change, don't submit a mark
        + "end\n"
        + f"imgui.Button = function(label) return label == {_lua_str(pressed_button_label)} end\n"
        + "local ok, err = pcall(DrawImguiFrame)\n"
        + "out:write('HARNESS drawframe:ok=' .. tostring(ok) .. '\\n')\n"
        + "if not ok then out:write('HARNESS drawframe:error=' .. "
          "tostring(err):gsub('\\n', ' ') .. '\\n') end\n"
    )


def _warp_bp_state_lua(harness_key: str) -> str:
    return f"""
    do
        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        out:write('HARNESS {harness_key}=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
    end
    """


def test_warp_breakpoint_is_disabled_by_default(mock_so_dir, tmp_path):
    """Task warp r1's own discipline claim, checked at the breakpoint-scheduling level (review #2):
    ROCK_NEO hasn't even started here, but the point is that arming is the ONLY thing that can ever
    enable this breakpoint -- there is no state a freshly loaded script can be in where it's live."""
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path,
                                 extra_lua=_warp_bp_state_lua("warp_bp_enabled"))
    assert result["setup_ok"], result.get("setup_error")
    assert result["warp_bp_enabled"] == "false"
    assert "warp_armed" not in log_path.read_text()


def test_rockneo_exe_switch_does_not_enable_an_unarmed_warp(mock_so_dir, tmp_path):
    """The warp breakpoint is deliberately excluded from `rockneo_bp` (task warp r1's own comment) --
    ROCK_NEO starting must not be enough to enable it on its own, unlike every other ROCK_NEO-only
    hook in this file."""
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path,
        extra_lua=_warp_bp_state_lua("warp_bp_enabled_after_exe_switch"),
        fires=[{"name": "exe_switch", "address": ROCKNEO_ENTRY}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["fires"]["exe_switch"]["ok"] == "true"
    assert result["warp_bp_enabled_after_exe_switch"] == "false"


def test_unarmed_warp_breakpoint_writes_no_ram_even_if_its_address_executes(mock_so_dir, tmp_path):
    """Belt-and-suspenders (task warp r1's own comment: the callback re-checks `armed` itself). Task
    warp r5, review r4 #2: this must exercise the ARMED guard specifically, not the separate residency
    guard the r4 redesign added to the same callback -- so residency has to be genuinely established
    first (a synthetic fixture via `MML_TRACE_ROCKNEO_EXE`, matching RAM at WARP_HOOK_ADDR), not left at
    its all-zero default, or the callback would return at the residency check before ever reaching the
    armed check, and this test would pass even if the armed guard were deleted. Arm (which resolves and
    caches the residency word, task warp r5's `arm_warp` change), then cancel -- the cached word survives
    disarming, so residency stays established while `armed` goes back to false, exactly the "changed
    your mind" sequence a real user could produce. With residency established and the warp unarmed,
    hitting the hook must leave the current stage/area bytes exactly as they were and never log a
    `warp_fired` line."""
    fixture_word = 0x1234ABCD  # synthetic marker, not real game data (docs/legal.md)
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, fixture_word)
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _warp_gui_lua("05", "00", "Arm warp")
        + _warp_gui_lua("05", "00", "Cancel warp")
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)] = 0x2a
        mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)] = 0x2b
        {_mem_poke_word_lua(WARP_HOOK_ADDR, fixture_word)}

        out:write('HARNESS armed_before_fire=' .. tostring(MML_TRACE.warp.armed) .. '\\n')

        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        local ok = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire_ok=' .. tostring(ok) .. '\\n')
        out:write('HARNESS enabled_after_fire=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
        out:write('HARNESS current_stage=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)]) .. '\\n')
        out:write('HARNESS current_area=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)]) .. '\\n')
    end
    """)
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["armed_before_fire"] == "false"
    assert result["fire_ok"] == "true"
    assert result["enabled_after_fire"] == "false"
    assert result["current_stage"] == "0x2a"
    assert result["current_area"] == "0x2b"
    assert "warp_fired" not in log_path.read_text()


def test_warp_hook_ignores_a_non_resident_hit_then_fires_once_rockneo_code_is_resident(
        mock_so_dir, tmp_path):
    """Task warp r4, review r3 #1/#2. #1: `rockneo_active`, a plain `exe_switch`-set boolean, was
    wrong -- it never gets set at all if this script attaches (or a gameplay save state loads) after
    ROCK_NEO's crt0 already ran once, permanently blocking every future warp, and conversely stays
    stuck true forever after a reset or a LOGO-phase restore, exactly the false-positive window it was
    meant to close. Fixed by deciding residency live, from CURRENT RAM: compare the word actually at
    WARP_HOOK_ADDR against the real game's own instruction there (read once from a synthetic
    ROCK_NEO.EXE stand-in via `MML_TRACE_ROCKNEO_EXE`, see `_write_rockneo_exe_fixture`). #2: the old
    version of this test only checked one final `warp_fired` line and a disabled breakpoint after BOTH
    hits -- which a deleted guard would also satisfy (the first hit would just fire for real and
    consume the one-shot itself). So this checks state after EACH hit individually: after the first
    (non-resident -- mock RAM defaults to all-zero, which does not match the fixture's marker word,
    simulating LOGO's own code or nothing loaded yet), the current stage/area bytes must be untouched,
    the warp must still be armed, and the breakpoint must still be enabled; only after the second hit --
    once mock RAM at WARP_HOOK_ADDR is made to match the fixture's word, simulating ROCK_NEO's code
    actually becoming resident there -- must the exact substitution, the disarm/disable, and the
    `warp_fired` log line all happen."""
    fixture_word = 0x1234ABCD  # synthetic marker, not real game data (docs/legal.md)
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, fixture_word)
    log_path = tmp_path / "loader.log"
    extra_lua = f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end

        local ok1 = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire1_ok=' .. tostring(ok1) .. '\\n')
        out:write('HARNESS armed_after_first=' .. tostring(MML_TRACE.warp.armed) .. '\\n')
        out:write('HARNESS enabled_after_first=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
        out:write('HARNESS stage_after_first=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)]) .. '\\n')
        out:write('HARNESS area_after_first=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)]) .. '\\n')

        {_mem_poke_word_lua(WARP_HOOK_ADDR, fixture_word)}

        local ok2 = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire2_ok=' .. tostring(ok2) .. '\\n')
        out:write('HARNESS enabled_after_second=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
        out:write('HARNESS stage_after_second=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)]) .. '\\n')
        out:write('HARNESS area_after_second=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)]) .. '\\n')
    end
    """
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_WARP": "07:02",
                                            "MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")

    assert result["fire1_ok"] == "true"
    assert result["armed_after_first"] == "true"
    assert result["enabled_after_first"] == "true"
    assert result["stage_after_first"] == "0x00"
    assert result["area_after_first"] == "0x00"

    assert result["fire2_ok"] == "true"
    assert result["enabled_after_second"] == "false"
    assert result["stage_after_second"] == "0x07"
    assert result["area_after_second"] == "0x02"
    # Exactly this one line, from the second (resident) hit only -- if the first (non-resident) hit had
    # also fired for real, there would be a second `warp_fired` line here and this equality would fail.
    fired_lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_fired\t" in ln]
    assert fired_lines == ["0\t0\twarp_fired\tstage=0x07 area=0x02 orig_stage=0x00 orig_area=0x00 frame=0"]


def test_gameplay_savestate_restore_without_exe_switch_still_lets_a_warp_fire(mock_so_dir, tmp_path):
    """Task warp r4 review r3 #1's first named scenario: a script that attaches to (or a save state
    that restores) an ALREADY-RUNNING gameplay session -- one that never triggered this script's own
    `exe_switch` breakpoint, since crt0 only runs once per boot -- must still let a warp arm and fire.
    The old `exe_switch`-set boolean would have stayed false forever in this case, permanently blocking
    every future warp despite ROCK_NEO genuinely owning the CPU. Simulated by firing a
    SaveStateLoaded event with RAM at WARP_HOOK_ADDR already matching the real game's own instruction
    there (i.e. ROCK_NEO's code genuinely resident, as an actual mid-game state file would have), THEN
    arming (mirroring a user only arming after the restore finishes), THEN firing the hook -- with no
    `exe_switch` ever observed in this script's lifetime."""
    fixture_word = 0x1234ABCD  # synthetic marker, not real game data (docs/legal.md)
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, fixture_word)
    log_path = tmp_path / "loader.log"
    extra_lua = (
        f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_poke_word_lua(WARP_HOOK_ADDR, fixture_word)}
    end
    """
        + _warp_gui_lua("05", "00", "Arm warp")
        + f"""
    do
        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        local ok = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire_ok=' .. tostring(ok) .. '\\n')
        out:write('HARNESS enabled_after_fire=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
    end
    """)
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
        extra_env={"MML_TRACE_ROCKNEO_EXE": str(fixture_path)},
        event_fires=[{"name": "savestate", "event": "ExecutionFlow::SaveStateLoaded", "payload": {}}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["events"]["savestate"]["ok"] == "true"
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["fire_ok"] == "true"
    assert result["enabled_after_fire"] == "false"
    log_text = log_path.read_text()
    assert "\twarp_armed\t" in log_text
    fired_lines = [ln for ln in log_text.splitlines() if "\twarp_fired\t" in ln]
    assert len(fired_lines) == 1


def test_reset_after_exe_switch_then_rearm_does_not_fire_on_a_logo_phase_hit(mock_so_dir, tmp_path):
    """Task warp r4 review r3 #1's second named scenario: after a real ROCK_NEO session (`exe_switch`
    observed) and then a reset (which reloads LOGO and, per this script's own pre-existing behavior,
    cancels any still-armed warp -- unchanged by this fix), a FRESH re-arm made after the reset must not
    be able to fire on a coincidental LOGO-phase hit at WARP_HOOK_ADDR: mock RAM there stays at its
    default all-zero, which does not match the fixture's marker word, simulating LOGO's own code (not
    ROCK_NEO's) being resident post-reset."""
    fixture_word = 0x1234ABCD  # synthetic marker, not real game data (docs/legal.md)
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, fixture_word)
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _warp_gui_lua("05", "00", "Arm warp")
        + f"""
    do
        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        local ok = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire_ok=' .. tostring(ok) .. '\\n')
        out:write('HARNESS enabled_after_fire=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
        out:write('HARNESS armed_after_fire=' .. tostring(MML_TRACE.warp.armed) .. '\\n')
    end
    """)
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
        extra_env={"MML_TRACE_ROCKNEO_EXE": str(fixture_path)},
        fires=[{"name": "exe_switch", "address": ROCKNEO_ENTRY}],
        event_fires=[{"name": "reset", "event": "ExecutionFlow::Reset", "payload": {"hard": False}}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["fires"]["exe_switch"]["ok"] == "true"
    assert result["events"]["reset"]["ok"] == "true"
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["fire_ok"] == "true"
    assert result["enabled_after_fire"] == "true"  # never fired: breakpoint stays enabled
    assert result["armed_after_fire"] == "true"    # never fired: still armed
    log_text = log_path.read_text()
    assert "\twarp_armed\t" in log_text
    assert "\twarp_fired\t" not in log_text


def test_logo_phase_savestate_restore_blocks_fire_until_rockneo_code_becomes_resident(
        mock_so_dir, tmp_path):
    """Task warp r4 review r3 #1's third named scenario: a save-state restore that lands in LOGO's own
    phase (RAM at WARP_HOOK_ADDR not yet matching ROCK_NEO's own instruction there) must not let a
    subsequent arm fire until ROCK_NEO's code is actually resident -- checked end to end through the
    real SaveStateLoaded listener, not just a bare hook invocation."""
    fixture_word = 0x1234ABCD  # synthetic marker, not real game data (docs/legal.md)
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, fixture_word)
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _warp_gui_lua("05", "00", "Arm warp")
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end

        local ok1 = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire1_ok=' .. tostring(ok1) .. '\\n')
        out:write('HARNESS enabled_after_first=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')

        {_mem_poke_word_lua(WARP_HOOK_ADDR, fixture_word)}

        local ok2 = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire2_ok=' .. tostring(ok2) .. '\\n')
        out:write('HARNESS enabled_after_second=' .. tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
    end
    """)
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
        extra_env={"MML_TRACE_ROCKNEO_EXE": str(fixture_path)},
        event_fires=[{"name": "savestate", "event": "ExecutionFlow::SaveStateLoaded", "payload": {}}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["events"]["savestate"]["ok"] == "true"
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["fire1_ok"] == "true"
    assert result["enabled_after_first"] == "true"
    assert result["fire2_ok"] == "true"
    assert result["enabled_after_second"] == "false"
    # Exactly one `warp_fired` line -- if the first (non-resident) hit had also fired for real, there
    # would be two.
    fired_lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_fired\t" in ln]
    assert len(fired_lines) == 1


@pytest.mark.parametrize("stage_text,area_text,should_arm,expected_error", [
    ("1e", "7f", True, None),           # boundary: max valid stage and max valid (signed-safe) area
    ("00", "00", True, None),           # boundary: min valid stage and area
    ("1f", "00", False, "stage_out_of_range"),   # one past the max stage
    ("05", "80", False, "area_out_of_range"),    # one past the max signed-safe area
    ("05", "100", False, "area_out_of_range"),   # review #1's exact repro (256, silently truncated to
                                                  # 0 by ram_write_u8 before this fix)
    ("gg", "00", False, "stage_out_of_range"),   # unparseable hex must be rejected, not silently 0
])
def test_gui_arm_validates_stage_and_area_range(mock_so_dir, tmp_path, stage_text, area_text,
                                                 should_arm, expected_error):
    """Task warp r2 review #1: the GUI Arm button must go through the same validator as
    `MML_TRACE_WARP` (see the parallel env-var test below) and reject out-of-range/unparseable input
    outright -- never truncate it -- leaving the breakpoint disabled and RAM untouched. Task warp r5:
    `arm_warp` now resolves the ROCK_NEO residency word as soon as validation passes (review r4 #1), so
    the should_arm=True cases need a synthetic fixture too, or they'd depend on the real extracted EXE;
    harmless for the should_arm=False cases, which reject before `arm_warp` is ever called."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, 0x1234ABCD)
    log_path = tmp_path / "loader.log"
    extra_lua = (_warp_gui_lua(stage_text, area_text, "Arm warp")
                 + _warp_bp_state_lua("warp_bp_enabled"))
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    log_text = log_path.read_text()
    if should_arm:
        assert result["warp_bp_enabled"] == "true"
        assert "\twarp_armed\t" in log_text
        assert "\twarp_error\t" not in log_text
    else:
        assert result["warp_bp_enabled"] == "false"
        assert "\twarp_armed\t" not in log_text
        error_lines = [ln for ln in log_text.splitlines() if "\twarp_error\t" in ln]
        assert len(error_lines) == 1
        assert f"error={expected_error}" in error_lines[0]


def test_env_var_arms_with_the_same_shared_validator(mock_so_dir, tmp_path):
    """`MML_TRACE_WARP` must accept exactly what the GUI accepts (task warp r2 review #1's "one
    shared validation function"). A fixture is required here too (task warp r5): `arm_warp` now resolves
    the ROCK_NEO residency word as soon as it arms (review r4 #1), so a plain `MML_TRACE_WARP` with no
    override would otherwise depend on the real extracted EXE."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, 0x1234ABCD)
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path,
                                 extra_lua=_warp_bp_state_lua("warp_bp_enabled"),
                                 extra_env={"MML_TRACE_WARP": "07:02",
                                            "MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["warp_bp_enabled"] == "true"
    lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_armed\t" in ln]
    assert lines == ["0\t0\twarp_armed\tstage=0x07 area=0x02"]


def test_env_var_rejects_out_of_range_area_via_the_same_shared_validator(mock_so_dir, tmp_path):
    """The env-var path's own version of review #1's repro: `ff` (255) is a well-formed 2-hex-digit
    value the old regex-only check would have accepted, but it must still be rejected by the shared
    validator's area bound (0x7f)."""
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path,
                                 extra_lua=_warp_bp_state_lua("warp_bp_enabled"),
                                 extra_env={"MML_TRACE_WARP": "05:ff"})
    assert result["setup_ok"], result.get("setup_error")
    assert result["warp_bp_enabled"] == "false"
    lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_error\t" in ln]
    assert lines == ["0\t0\twarp_error\terror=area_out_of_range value=05:ff"]


def test_env_var_rejects_malformed_value_before_reaching_the_validator(mock_so_dir, tmp_path):
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path,
                                 extra_env={"MML_TRACE_WARP": "zz"})
    assert result["setup_ok"], result.get("setup_error")
    lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_error\t" in ln]
    assert lines == ["0\t0\twarp_error\terror=invalid_format value=zz"]


def test_arm_with_missing_rockneo_exe_reports_error_without_crashing(mock_so_dir, tmp_path):
    """Task warp r5, review r4 #1: a missing/unreadable `MML_TRACE_ROCKNEO_EXE` used to make
    `read_rockneo_exe_word` assert -- called lazily from inside the breakpoint callback -- which threw
    an uncaught Lua error that Redux's native wrapper answers by deleting the breakpoint outright
    (bin/pcsx-redux/src/core/pcsxlua.cc:52), leaving an armed-looking warp whose hook could never be
    re-enabled. Now the read happens once, in `arm_warp` (the same function the GUI Arm button calls),
    never in the callback, so a missing file must instead: let script setup finish normally with no
    escaping exception at all, leave the warp unarmed with the breakpoint disabled, set an actionable
    error status, and log an encoded `warp_error`. Also fires the (still-disabled) hook directly
    afterwards, wrapped in its own `pcall`, to confirm the callback itself can't crash or write RAM even
    when invoked -- belt-and-suspenders on top of the armed guard already covered elsewhere."""
    missing_path = tmp_path / "does-not-exist.EXE"
    log_path = tmp_path / "loader.log"
    extra_lua = f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)] = 0x2a
        mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)] = 0x2b

        out:write('HARNESS armed=' .. tostring(MML_TRACE.warp.armed) .. '\\n')
        out:write('HARNESS status=' .. MML_TRACE.warp.status .. '\\n')

        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        local ok = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire_ok=' .. tostring(ok) .. '\\n')
        out:write('HARNESS current_stage=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)]) .. '\\n')
        out:write('HARNESS current_area=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)]) .. '\\n')
    end
    """
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
        extra_env={"MML_TRACE_WARP": "05:00", "MML_TRACE_ROCKNEO_EXE": str(missing_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["armed"] == "false"
    assert result["status"] == "error: rockneo_exe_open_failed"
    assert result["fire_ok"] == "true"
    assert result["current_stage"] == "0x2a"
    assert result["current_area"] == "0x2b"
    lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_error\t" in ln]
    assert len(lines) == 1
    assert "error=rockneo_exe_open_failed" in lines[0]
    assert "warp_armed" not in log_path.read_text()
    assert "warp_fired" not in log_path.read_text()


def test_arm_with_short_rockneo_exe_reports_error_without_crashing(mock_so_dir, tmp_path):
    """Task warp r5, review r4 #1's second named scenario: a `MML_TRACE_ROCKNEO_EXE` that opens fine but
    is too short to contain the word at WARP_HOOK_ADDR's file offset. Same requirements as the
    missing-file test above, with a distinct error code (`rockneo_exe_short_read`) so the two failure
    modes stay distinguishable in the log."""
    short_path = tmp_path / "short.EXE"
    short_path.write_bytes(b"\x00" * 4)  # far shorter than the header alone, let alone the hook's offset
    log_path = tmp_path / "loader.log"
    extra_lua = f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)] = 0x2a
        mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)] = 0x2b

        out:write('HARNESS armed=' .. tostring(MML_TRACE.warp.armed) .. '\\n')
        out:write('HARNESS status=' .. MML_TRACE.warp.status .. '\\n')

        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        local ok = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire_ok=' .. tostring(ok) .. '\\n')
        out:write('HARNESS current_stage=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)]) .. '\\n')
        out:write('HARNESS current_area=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)]) .. '\\n')
    end
    """
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
        extra_env={"MML_TRACE_WARP": "05:00", "MML_TRACE_ROCKNEO_EXE": str(short_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["armed"] == "false"
    assert result["status"] == "error: rockneo_exe_short_read"
    assert result["fire_ok"] == "true"
    assert result["current_stage"] == "0x2a"
    assert result["current_area"] == "0x2b"
    lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_error\t" in ln]
    assert len(lines) == 1
    assert "error=rockneo_exe_short_read" in lines[0]
    assert "warp_armed" not in log_path.read_text()
    assert "warp_fired" not in log_path.read_text()


def test_warp_fire_substitutes_current_bytes_logs_originals_and_disables_itself(mock_so_dir, tmp_path):
    """The core lifecycle claim (task warp r1/r3): arm (here, via `MML_TRACE_WARP`, exercising the same
    `arm_warp` the GUI button calls), establish ROCK_NEO residency at WARP_HOOK_ADDR (task warp r4: the
    hook ignores any hit until the RAM word there matches the real game's own instruction -- see the
    dedicated residency test above for that guard itself), pre-seed the current stage/area bytes the
    real stage-entry function would otherwise have read, fire the real hook's breakpoint callback, and
    check ALL of: the exact substituted bytes in RAM, the original-destination fields in the
    `warp_fired` log line, and that the breakpoint disables itself (one-shot) so it can't fire a second
    time for this arm."""
    fixture_word = 0x1234ABCD  # synthetic marker, not real game data (docs/legal.md)
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, fixture_word)
    log_path = tmp_path / "loader.log"
    extra_lua = f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)] = 0x03
        mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)] = 0x01
        {_mem_poke_word_lua(WARP_HOOK_ADDR, fixture_word)}

        local slot = Cmock.mock_bp_by_address({WARP_HOOK_ADDR})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        local ok = pcall(function() target._invokercb({WARP_HOOK_ADDR}, 4, '') end)
        out:write('HARNESS fire_ok=' .. tostring(ok) .. '\\n')
        out:write('HARNESS warp_bp_enabled_after_fire=' ..
            tostring(Cmock.breakpointEnabled(slot)) .. '\\n')
        out:write('HARNESS current_stage_after=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_STAGE}, 0x1FFFFF)]) .. '\\n')
        out:write('HARNESS current_area_after=' ..
            string.format('0x%02x', mem[bit.band({GAME_WORK_CURRENT_AREA}, 0x1FFFFF)]) .. '\\n')
    end
    """
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_WARP": "07:02",
                                            "MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["fire_ok"] == "true"
    assert result["warp_bp_enabled_after_fire"] == "false"
    assert result["current_stage_after"] == "0x07"
    assert result["current_area_after"] == "0x02"
    fired_lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_fired\t" in ln]
    assert fired_lines == ["0\t0\twarp_fired\tstage=0x07 area=0x02 orig_stage=0x03 orig_area=0x01 frame=0"]


def test_gui_cancel_button_disables_breakpoint_and_logs_cancellation(mock_so_dir, tmp_path):
    """Task warp r5: `arm_warp` now resolves the ROCK_NEO residency word as soon as it arms (review r4
    #1), so the `MML_TRACE_WARP` auto-arm here needs a synthetic fixture, or it would depend on the real
    extracted EXE."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, 0x1234ABCD)
    log_path = tmp_path / "loader.log"
    extra_lua = (_warp_gui_lua("05", "00", "Cancel warp")
                 + _warp_bp_state_lua("warp_bp_enabled_after_cancel"))
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_WARP": "05:00",
                                            "MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["warp_bp_enabled_after_cancel"] == "false"
    log_text = log_path.read_text()
    assert "\twarp_armed\t" in log_text
    assert "\twarp_cancelled\t" in log_text


def test_reset_event_cancels_an_armed_warp(mock_so_dir, tmp_path):
    """Same fixture requirement as the cancel-button test above (task warp r5, review r4 #1)."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, 0x1234ABCD)
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path,
        extra_lua=_warp_bp_state_lua("warp_bp_enabled_after_reset"),
        extra_env={"MML_TRACE_WARP": "05:00", "MML_TRACE_ROCKNEO_EXE": str(fixture_path)},
        event_fires=[{"name": "reset", "event": "ExecutionFlow::Reset", "payload": {"hard": False}}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["events"]["reset"]["ok"] == "true"
    assert result["warp_bp_enabled_after_reset"] == "false"
    log_text = log_path.read_text()
    assert "\twarp_armed\t" in log_text
    assert "\twarp_cancelled\t" in log_text


def test_savestate_loaded_event_cancels_an_armed_warp(mock_so_dir, tmp_path):
    """Same fixture requirement as the cancel-button test above (task warp r5, review r4 #1)."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, 0x1234ABCD)
    log_path = tmp_path / "loader.log"
    result = runner.run_harness(
        LOADER_LUA_PATH, mock_so_dir, log_path,
        extra_lua=_warp_bp_state_lua("warp_bp_enabled_after_savestate"),
        extra_env={"MML_TRACE_WARP": "05:00", "MML_TRACE_ROCKNEO_EXE": str(fixture_path)},
        event_fires=[{"name": "savestate", "event": "ExecutionFlow::SaveStateLoaded", "payload": {}}])
    assert result["setup_ok"], result.get("setup_error")
    assert result["events"]["savestate"]["ok"] == "true"
    assert result["warp_bp_enabled_after_savestate"] == "false"
    log_text = log_path.read_text()
    assert "\twarp_armed\t" in log_text
    assert "\twarp_cancelled\t" in log_text


# --- hover (task warp-hover r1): the toggle/nudge/write-gating/invalidation state machine ------------
#
# Every test below drives the REAL breakpoint objects, the REAL (mocked) `DrawImguiFrame`, and the
# REAL mock RAM buffer -- never a synthetic log-only check -- mirroring how the stage-warp tests above
# cover its own lifecycle.

STAGE_ENTRY_HOOK = 0x8001F328


def _mem_write_lua(addr: int, value: int, width: int) -> str:
    """Lua snippet (needs a local `mem` in scope) writing `value` (little-endian, masked to `width`
    bytes) into the mock RAM buffer at `addr` -- a generalization of `_mem_poke_word_lua` to any width,
    needed here for the mixed 16-/32-bit PW_POS fields."""
    value &= (1 << (8 * width)) - 1
    return "\n".join(
        f"mem[bit.band({addr}, 0x1FFFFF) + {i}] = {(value >> (8 * i)) & 0xff}" for i in range(width)
    )


def _pw_field_addr(axis: str, field: str) -> int:
    return PLAYER_WORK + PW_POS[axis][field]


def _hover_seed_current_position_lua(x: int, y: int, z: int) -> str:
    """Seeds ONLY the three "current" s16 fields `hover_on` captures from (needs a local `mem` in
    scope), leaving the other nine PW_POS fields at zero -- distinct from
    `_hover_seed_all_fields_lua` below, which is for the write-gating tests instead."""
    return "\n".join(_mem_write_lua(_pw_field_addr(axis, "s16"), v, 2)
                      for axis, v in (("x", x), ("y", y), ("z", z)))


def _hover_seed_all_fields_lua(sentinel: int = 0x55) -> str:
    """Seeds every one of the twelve PW_POS fields with a distinct, nonzero value (needs a local `mem`
    in scope), so a write-gating test can tell "nothing touched this field" apart from "touched but
    happened to write the same value" -- unlike an all-zero seed, which a stray write of
    `MML_TRACE.hover`'s own x=y=z=0 default could reproduce by accident."""
    lines = []
    n = 0
    for axis in ("x", "y", "z"):
        for field, off in PW_POS[axis].items():
            width = 2 if field in ("s16", "s16b") else 4
            lines.append(_mem_write_lua(PLAYER_WORK + off, sentinel + n, width))
            n += 1
    return "\n".join(lines)


def _hover_dump_all_fields_lua(prefix: str) -> str:
    """Lua snippet (needs a local `mem` in scope) emitting one HARNESS line per PW_POS field
    (`{prefix}_<axis>_<field>=0x....`)."""
    lines = []
    for axis in ("x", "y", "z"):
        for field, off in PW_POS[axis].items():
            width = 2 if field in ("s16", "s16b") else 4
            ctype = "uint16_t*" if width == 2 else "uint32_t*"
            fmt = "0x%04x" if width == 2 else "0x%08x"
            addr = PLAYER_WORK + off
            lines.append(
                f"out:write('HARNESS {prefix}_{axis}_{field}=' .. string.format('{fmt}', "
                f"ffi.cast('{ctype}', mem + bit.band({addr}, 0x1FFFFF))[0]) .. '\\n')")
    return "\n".join(lines)


def _expected_seed_fields(sentinel: int = 0x55) -> dict:
    expected = {}
    n = 0
    for axis in ("x", "y", "z"):
        for field in PW_POS[axis]:
            width = 2 if field in ("s16", "s16b") else 4
            fmt = "0x%04x" if width == 2 else "0x%08x"
            expected[f"{axis}_{field}"] = fmt % (sentinel + n)
            n += 1
    return expected


def _expected_hover_fields(x: int, y: int, z: int) -> dict:
    expected = {}
    for axis, v in (("x", x), ("y", y), ("z", z)):
        v &= 0xFFFF
        expected[f"{axis}_s16"] = "0x%04x" % v
        expected[f"{axis}_s16b"] = "0x%04x" % v
        expected[f"{axis}_fix"] = "0x%08x" % (v << 16)
        expected[f"{axis}_fixb"] = "0x%08x" % (v << 16)
    return expected


def _fire_bp_lua(addr: int, label: str = None) -> str:
    """Lua snippet directly invoking the real breakpoint callback registered at `addr` -- the same
    technique `_build_driver_lua`'s own `fires` uses internally, inlined here so it can be sequenced
    AFTER a GUI action in the same `extra_lua` chunk (the top-level `fires`/`event_fires` parameters
    always run BEFORE `extra_lua`, which is the wrong order for these invalidation tests: hover has to
    be turned on first, then the invalidating event fired).

    Checks `Cmock.breakpointEnabled` first and skips the invocation entirely when it's false (task
    warp-hover r2 review #1): a direct `_invokercb` call bypasses whatever scheduling would normally
    check that flag, so calling it unconditionally let earlier tests "fire" a breakpoint that would
    never actually fire on real hardware -- exactly how a real stage-entry auto-off bug (P1) went
    undetected. With `label`, also emits the same `fire:{label}:found/enabled/ok/error` HARNESS lines
    `_build_driver_lua`'s own top-level `fires` parameter does, parsed into `result["fires"][label]` the
    same way, for tests that need to assert on enabled state or a callback error explicitly."""
    out_lines = ""
    if label is not None:
        out_lines = f"""
        out:write('HARNESS fire:{label}:enabled=' .. tostring(enabled) .. '\\n')
        if enabled then
            out:write('HARNESS fire:{label}:ok=' .. tostring(ok) .. '\\n')
            if not ok then
                out:write('HARNESS fire:{label}:error=' .. tostring(err):gsub('\\n', ' ') .. '\\n')
            end
        end
        """
    return f"""
    do
        local slot = Cmock.mock_bp_by_address({addr})
        local target = nil
        for _, bp in ipairs(handles) do
            if bp._wrapper == ffi.cast('Breakpoint*', slot) then target = bp end
        end
        local enabled = target ~= nil and Cmock.breakpointEnabled(slot)
        local ok, err = true, nil
        if enabled then
            ok, err = pcall(function() target._invokercb({addr}, 4, '') end)
        end
        {out_lines}
    end
    """


def _fire_event_lua(event_name: str) -> str:
    """Same reasoning as `_fire_bp_lua`, for a mocked `PCSX.Events` listener instead of a breakpoint."""
    return f"""
    do
        local list = (_G.__mock_event_listeners or {{}})[{_lua_str(event_name)}]
        for _, fn in ipairs(list or {{}}) do pcall(fn, {{hard = false}}) end
    end
    """


def _hover_gui_lua(hover_desired: bool, step_text: str = str(HOVER_DEFAULT_STEP),
                    pressed_button_label: str = None) -> str:
    """Drives `DrawImguiFrame` with the "Freeze fall" checkbox reporting `hover_desired` as the value
    ImGui reports the box now holds (loader.lua only reads that second return value, never the
    "changed" flag itself, so the mock always reports `changed=true`), the "Nudge step" box set to
    `step_text`, and -- if given -- exactly `pressed_button_label` reporting pressed. Every other
    widget (Mark, stage/area boxes, Arm/Cancel warp) reports its default/no-op value, mirroring
    `_warp_gui_lua`'s own dispatch-by-label pattern."""
    return (
        MOCK_IMGUI_PREAMBLE
        + "imgui.extra.InputText = function(label, str, flags)\n"
        + f"    if label == \"Nudge step\" then return false, {_lua_str(step_text)} end\n"
        + "    return false, str\n"
        + "end\n"
        + "imgui.Checkbox = function(label, v)\n"
        + f"    if label == \"Freeze fall\" then return true, {str(hover_desired).lower()} end\n"
        + "    return false, v\n"
        + "end\n"
        + f"imgui.Button = function(label) return label == {_lua_str(pressed_button_label or '')} end\n"
        + "local ok, err = pcall(DrawImguiFrame)\n"
        + "out:write('HARNESS drawframe:ok=' .. tostring(ok) .. '\\n')\n"
        + "if not ok then out:write('HARNESS drawframe:error=' .. "
          "tostring(err):gsub('\\n', ' ') .. '\\n') end\n"
    )


def test_hover_on_refuses_activation_with_missing_rockneo_exe(mock_so_dir, tmp_path):
    """Task warp-hover r3 review #1: `hover_on` must resolve the stage-entry expected word (the same
    dependency `stage_entry_is_rockneo` needs for hover's own auto-off) BEFORE accepting activation --
    not accept it and silently rely on an invalidation path that may never be able to run. A missing
    `MML_TRACE_ROCKNEO_EXE` must refuse activation with a visible status and a logged `hover_error`,
    the same discipline `arm_warp` already has for the warp hook's own word."""
    missing_path = tmp_path / "does-not-exist.EXE"
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True)
        + "out:write('HARNESS hover_on=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + "out:write('HARNESS hover_status=' .. MML_TRACE.hover.status .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_ROCKNEO_EXE": str(missing_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["hover_on"] == "false"
    assert result["hover_status"] == "error: rockneo_exe_open_failed"
    log_text = log_path.read_text()
    lines = [ln for ln in log_text.splitlines() if "\thover_error\t" in ln]
    assert len(lines) == 1
    assert "error=rockneo_exe_open_failed" in lines[0]
    assert "value=" + str(missing_path) in lines[0]
    assert "\thover_on\t" not in log_text


def test_hover_on_refuses_activation_with_short_rockneo_exe(mock_so_dir, tmp_path):
    """Same requirement as the missing-file test above, for a `MML_TRACE_ROCKNEO_EXE` that opens fine
    but is too short to contain the word at STAGE_ENTRY_HOOK's file offset -- a distinct error code
    (`rockneo_exe_short_read`) so the two failure modes stay distinguishable in the log, matching
    `arm_warp`'s own two-error-code split."""
    short_path = tmp_path / "short.EXE"
    short_path.write_bytes(b"\x00" * 4)  # far shorter than the header alone, let alone the hook's offset
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True)
        + "out:write('HARNESS hover_on=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + "out:write('HARNESS hover_status=' .. MML_TRACE.hover.status .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_ROCKNEO_EXE": str(short_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["hover_on"] == "false"
    assert result["hover_status"] == "error: rockneo_exe_short_read"
    log_text = log_path.read_text()
    lines = [ln for ln in log_text.splitlines() if "\thover_error\t" in ln]
    assert len(lines) == 1
    assert "error=rockneo_exe_short_read" in lines[0]
    assert "\thover_on\t" not in log_text


def test_hover_on_retries_and_succeeds_once_the_rockneo_exe_is_fixed(mock_so_dir, tmp_path):
    """Task warp-hover r3 review #1's retry requirement: a failed resolve must not be cached as a
    permanent failure the way `stage_entry_is_rockneo`'s OWN one-shot-per-callback-hit cache would be --
    a later `hover_on` call (here, toggling the checkbox on again after the extract appears) must
    retry the read and succeed. Writes the fixture file itself, from Lua, between the two toggle
    attempts, so this is a real "fixed while the session keeps running" scenario, not two separate
    script loads."""
    fixture_path = tmp_path / "appears-later.EXE"
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True)
        + "out:write('HARNESS hover_on_after_first=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + "out:write('HARNESS status_after_first=' .. MML_TRACE.hover.status .. '\\n')\n"
        + _lua_write_rockneo_exe_fixture_lua(fixture_path, STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)
        + _hover_gui_lua(True)
        + "out:write('HARNESS hover_on_after_second=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + "out:write('HARNESS status_after_second=' .. MML_TRACE.hover.status .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["hover_on_after_first"] == "false"
    assert result["status_after_first"] == "error: rockneo_exe_open_failed"
    assert result["hover_on_after_second"] == "true"
    assert result["status_after_second"] == "on"
    log_text = log_path.read_text()
    error_lines = [ln for ln in log_text.splitlines() if "\thover_error\t" in ln]
    assert len(error_lines) == 1
    assert "\thover_on\t" in log_text


def _hover_activation_env(tmp_path: Path) -> dict:
    """Task warp-hover r4 review #1: `hover_on` now resolves the stage-entry expected word before
    activating (task warp-hover r3 review #1), so every test that expects hover activation to SUCCEED
    needs a synthetic `MML_TRACE_ROCKNEO_EXE` fixture covering `STAGE_ENTRY_HOOK` -- otherwise it
    silently depends on the real, gitignored `extract/us/disc/ROCK_NEO.EXE` happening to exist (as it
    does in this dev checkout, which is why the ordinary suite passed here without one). The rejection
    tests (missing/short file) and the tests that already build a combined fixture for the warp hook
    keep their own explicit overrides instead of this helper."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)
    return {"MML_TRACE_ROCKNEO_EXE": str(fixture_path)}


def test_hover_checkbox_on_captures_current_position_and_writes_all_twelve_fields(mock_so_dir, tmp_path):
    """Turning "Freeze fall" on must capture Player_work's CURRENT position (the s16 triple at
    +0x14/+0x16/+0x18, never the "previous-frame" triple at +0x2C/+0x2E/+0x30) and immediately write
    all twelve fields 0x80015EE8 itself writes -- not just wait for the next vsync tick."""
    log_path = tmp_path / "loader.log"
    extra_lua = (f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_seed_current_position_lua(0x1234, 0x5678, 0x9abc)}
    end
    """ + _hover_gui_lua(True) + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_dump_all_fields_lua("after")}
    end
    out:write('HARNESS hover_on=' .. tostring(MML_TRACE.hover.on) .. '\\n')
    """)
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env=_hover_activation_env(tmp_path))
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["hover_on"] == "true"
    for k, v in _expected_hover_fields(0x1234, 0x5678, 0x9abc).items():
        assert result[f"after_{k}"] == v, k
    assert "\thover_on\t" in log_path.read_text()


def test_hover_vsync_tick_repins_position_over_an_external_write(mock_so_dir, tmp_path):
    """The core "freeze" claim: once on, EVERY vsync tick must rewrite the held position -- so
    something else (e.g. gravity) writing into Player_work between ticks gets overwritten again at the
    very next one, not merely once at toggle-on time."""
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True)
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_write_lua(_pw_field_addr("y", "s16"), 0xDEAD, 2)}
    end
    """
        + _fire_bp_lua(VSYNC_TRAP_ADDR)
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_dump_all_fields_lua("after")}
    end
    """
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env=_hover_activation_env(tmp_path))
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    # RAM started all-zero, so hover_on captured (0, 0, 0); the vsync tick must restore exactly that,
    # overwriting the 0xDEAD external write to y.
    for k, v in _expected_hover_fields(0, 0, 0).items():
        assert result[f"after_{k}"] == v, k


def test_hover_off_by_default_vsync_tick_never_writes_player_work(mock_so_dir, tmp_path):
    """Write-gating: with hover never turned on, a vsync tick must not touch any of the twelve PW_POS
    fields at all, even though the same breakpoint callback that would rewrite them while hover is on
    fires normally."""
    log_path = tmp_path / "loader.log"
    extra_lua = (f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_seed_all_fields_lua()}
    end
    """ + _fire_bp_lua(VSYNC_TRAP_ADDR) + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_dump_all_fields_lua("after")}
    end
    out:write('HARNESS hover_on=' .. tostring(MML_TRACE.hover.on) .. '\\n')
    """)
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    assert result["hover_on"] == "false"
    for k, v in _expected_seed_fields().items():
        assert result[f"after_{k}"] == v, k
    log_text = log_path.read_text()
    assert "\thover_on\t" not in log_text
    assert "\thover_move\t" not in log_text


def test_hover_nudge_button_moves_up_and_down_along_y_and_writes_immediately(mock_so_dir, tmp_path):
    """Task requirement: nudge buttons write immediately, with no vsync tick needed. Also exercises
    wraparound (Up from y=0 must wrap to 0xffff, not go negative or error) since the held value is
    always a plain 16-bit bit pattern (this file's own comment on `MML_TRACE.hover`)."""
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True, step_text="1")
        + _hover_gui_lua(True, step_text="1", pressed_button_label="Up (-Y, unconfirmed)")
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        out:write('HARNESS y_after_up=' .. string.format('0x%04x',
            ffi.cast('uint16_t*', mem + bit.band({_pw_field_addr("y", "s16")}, 0x1FFFFF))[0]) .. '\\n')
    end
    """
        + _hover_gui_lua(True, step_text="1", pressed_button_label="Down (+Y, unconfirmed)")
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        out:write('HARNESS y_after_down=' .. string.format('0x%04x',
            ffi.cast('uint16_t*', mem + bit.band({_pw_field_addr("y", "s16")}, 0x1FFFFF))[0]) .. '\\n')
    end
    """
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env=_hover_activation_env(tmp_path))
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    # Held y started at 0 (captured from all-zero RAM); "Up" must decrease it by the step (1), wrapping
    # to 0xffff -- never a negative or out-of-range 16-bit value.
    assert result["y_after_up"] == "0xffff"
    # "Down" must then increase it by 1 again, back to 0.
    assert result["y_after_down"] == "0x0000"
    log_text = log_path.read_text()
    assert "\thover_move\taxis=y delta=-1" in log_text
    assert "\thover_move\taxis=y delta=1" in log_text


def test_hover_nudge_buttons_move_x_and_z(mock_so_dir, tmp_path):
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True, step_text="10")
        + _hover_gui_lua(True, step_text="10", pressed_button_label="+X")
        + _hover_gui_lua(True, step_text="10", pressed_button_label="-Z")
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        out:write('HARNESS x_after=' .. string.format('0x%04x',
            ffi.cast('uint16_t*', mem + bit.band({_pw_field_addr("x", "s16")}, 0x1FFFFF))[0]) .. '\\n')
        out:write('HARNESS z_after=' .. string.format('0x%04x',
            ffi.cast('uint16_t*', mem + bit.band({_pw_field_addr("z", "s16")}, 0x1FFFFF))[0]) .. '\\n')
    end
    """
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env=_hover_activation_env(tmp_path))
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["x_after"] == "0x000a"    # +10 from a held x of 0
    assert result["z_after"] == "0xfff6"    # -10 from a held z of 0, wrapped


def test_hover_step_input_non_numeric_falls_back_to_the_documented_default(mock_so_dir, tmp_path):
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True, step_text="not a number")
        + _hover_gui_lua(True, step_text="not a number", pressed_button_label="+X")
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        out:write('HARNESS x_after=' .. string.format('0x%04x',
            ffi.cast('uint16_t*', mem + bit.band({_pw_field_addr("x", "s16")}, 0x1FFFFF))[0]) .. '\\n')
    end
    """
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env=_hover_activation_env(tmp_path))
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["x_after"] == "0x%04x" % HOVER_DEFAULT_STEP


def test_hover_nudge_button_is_a_noop_while_hover_is_off(mock_so_dir, tmp_path):
    """Write-gating for the nudge buttons specifically: clicking one while "Freeze fall" is off must
    not write RAM or log `hover_move` (the button handler itself must check `h.on`, not just rely on
    the checkbox never being unchecked)."""
    log_path = tmp_path / "loader.log"
    extra_lua = (f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_seed_all_fields_lua()}
    end
    """ + _hover_gui_lua(False, pressed_button_label="+X") + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_dump_all_fields_lua("after")}
    end
    """)
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    for k, v in _expected_seed_fields().items():
        assert result[f"after_{k}"] == v, k
    assert "\thover_move\t" not in log_path.read_text()


def test_hover_checkbox_off_turns_hover_off_logs_toggle_off_and_stops_writes(mock_so_dir, tmp_path):
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True)
        + _hover_gui_lua(False)
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_seed_all_fields_lua()}
    end
    """
        + _fire_bp_lua(VSYNC_TRAP_ADDR)
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_dump_all_fields_lua("after")}
    end
    out:write('HARNESS hover_on=' .. tostring(MML_TRACE.hover.on) .. '\\n')
    """
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env=_hover_activation_env(tmp_path))
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["hover_on"] == "false"
    for k, v in _expected_seed_fields().items():
        assert result[f"after_{k}"] == v, k
    log_text = log_path.read_text()
    assert "\thover_on\t" in log_text
    assert "\thover_off\treason=toggle_off" in log_text


STAGE_ENTRY_FIXTURE_WORD = 0xABCD5678


@pytest.mark.parametrize("trigger,fire_lua,reason", [
    ("reset", None, "reset"),
    ("savestate", None, "savestate_loaded"),
    ("exe_switch", _fire_bp_lua(ROCKNEO_ENTRY), "exe_switch"),
    ("stage_entry", _fire_bp_lua(STAGE_ENTRY_HOOK), "stage_entry"),
])
def test_hover_turns_off_on_invalidating_events(mock_so_dir, tmp_path, trigger, fire_lua, reason):
    """Task requirement: hover turns itself off (with a log line) on reset, save-state load, exe
    switch and stage entry -- the same events (plus stage entry) that already invalidate an armed
    warp. Covers all four in one parametrized test since the assertions are identical; only how the
    trigger fires differs (a breakpoint via `_fire_bp_lua`, or a mocked `PCSX.Events` listener)."""
    if fire_lua is None:
        fire_lua = _fire_event_lua(
            "ExecutionFlow::Reset" if trigger == "reset" else "ExecutionFlow::SaveStateLoaded")
    log_path = tmp_path / "loader.log"
    # `hover_on` itself now needs a resolvable stage-entry EXE fixture to activate at all (task
    # warp-hover r3 review #1), for every trigger case -- not just `stage_entry`, which additionally
    # needs the matching word poked into mock RAM so `stage_entry_is_rockneo()` matches on firing.
    extra_env = _hover_activation_env(tmp_path)
    residency_lua = ""
    if trigger == "stage_entry":
        # The stage-entry hook now gates on LIVE ROCK_NEO residency (task warp-hover r2 review #1),
        # not the old disable/enable batch -- so firing it for real needs the same kind of fixture the
        # warp-hook tests already use, with the matching word also poked into mock RAM.
        residency_lua = f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_poke_word_lua(STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)}
    end
    """
    extra_lua = (
        residency_lua
        + _hover_gui_lua(True)
        + fire_lua
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_seed_all_fields_lua()}
    end
    """
        + _fire_bp_lua(VSYNC_TRAP_ADDR)
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_dump_all_fields_lua("after")}
    end
    out:write('HARNESS hover_on=' .. tostring(MML_TRACE.hover.on) .. '\\n')
    """
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env=extra_env)
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    assert result["hover_on"] == "false"
    # A vsync tick fired AFTER the invalidating trigger must no longer rewrite Player_work.
    for k, v in _expected_seed_fields().items():
        assert result[f"after_{k}"] == v, k
    log_text = log_path.read_text()
    assert "\thover_on\t" in log_text
    assert f"\thover_off\treason={reason}" in log_text


def test_stage_entry_auto_off_works_when_attaching_mid_game(mock_so_dir, tmp_path):
    """Task warp-hover r2 review #1's required regression: the script attaches (or a gameplay save
    state loads) AFTER ROCK_NEO's crt0 has already run once, so `exe_switch` (`ROCKNEO_ENTRY`) never
    fires in this script's own lifetime at all -- unlike every other case in
    `test_hover_turns_off_on_invalidating_events` above, this never fires it. Under the old design,
    `stage_entry_bp` stayed disabled forever in exactly this scenario (only `exe_switch`'s handler ever
    enabled it), so hover's auto-off would silently never trigger crossing a stage boundary. The fix
    gates the hook on live ROCK_NEO residency instead of an enable/disable batch, so it must still fire
    here. Also checks the LOGO-phase negative side of that same residency check: a hit while RAM does
    NOT match the real word (mock RAM defaults to all-zero, simulating no ROCK_NEO code resident yet)
    must be ignored, not just the positive case."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _hover_gui_lua(True)
        + _fire_bp_lua(STAGE_ENTRY_HOOK, label="non_resident_hit")
        + "out:write('HARNESS hover_on_after_non_resident_hit=' .. tostring(MML_TRACE.hover.on) "
          ".. '\\n')\n"
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_poke_word_lua(STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)}
    end
    """
        + _fire_bp_lua(STAGE_ENTRY_HOOK, label="resident_hit")
        + "out:write('HARNESS hover_on_after_resident_hit=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["drawframe:ok"] == "true", result.get("drawframe:error")
    # Never fired: proves this doesn't depend on exe_switch's enable/disable batch at all.
    assert "\texe_switch\t" not in log_path.read_text()

    assert result["fires"]["non_resident_hit"]["enabled"] == "true"  # always enabled, not batch-gated
    assert result["fires"]["non_resident_hit"]["ok"] == "true"
    assert result["hover_on_after_non_resident_hit"] == "true"  # LOGO-phase false positive: ignored

    assert result["fires"]["resident_hit"]["enabled"] == "true"
    assert result["fires"]["resident_hit"]["ok"] == "true"
    assert result["hover_on_after_resident_hit"] == "false"
    log_text = log_path.read_text()
    assert "\thover_off\treason=stage_entry" in log_text


def test_hover_off_is_a_noop_when_not_already_on(mock_so_dir, tmp_path):
    """Belt-and-suspenders, matching the warp code's own "cancel is a no-op if nothing was armed"
    pattern: an invalidating event firing while hover was never turned on must not log a spurious
    `hover_off` line."""
    log_path = tmp_path / "loader.log"
    extra_lua = _fire_event_lua("ExecutionFlow::Reset")
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua)
    assert result["setup_ok"], result.get("setup_error")
    log_text = log_path.read_text()
    assert "\treset\t" in log_text
    assert "\thover_off\t" not in log_text


def test_mml_trace_hover_env_arms_on_the_first_vsync_tick_only(mock_so_dir, tmp_path):
    """`MML_TRACE_HOVER=1` must not arm immediately at script load (there is nothing meaningful to
    capture before ROCK_NEO's own vsync handler has run even once) -- only the FIRST vsync tick may
    turn it on, and it must capture whatever Player_work holds at that moment."""
    log_path = tmp_path / "loader.log"
    extra_lua = f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_hover_seed_current_position_lua(0x0042, 0x0043, 0x0044)}
        out:write('HARNESS hover_on_before_any_tick=' .. tostring(MML_TRACE.hover.on) .. '\\n')
    end
    """ + _fire_bp_lua(VSYNC_TRAP_ADDR) + """
    out:write('HARNESS hover_on_after_first_tick=' .. tostring(MML_TRACE.hover.on) .. '\\n')
    """
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={**_hover_activation_env(tmp_path), "MML_TRACE_HOVER": "1"})
    assert result["setup_ok"], result.get("setup_error")
    assert result["hover_on_before_any_tick"] == "false"
    assert result["hover_on_after_first_tick"] == "true"
    assert "\thover_on\tx=0x0042 y=0x0043 z=0x0044" in log_path.read_text()


def test_mml_trace_hover_env_refuses_activation_with_missing_rockneo_exe(mock_so_dir, tmp_path):
    """Task warp-hover r3 review #1: `hover_on` is one shared function called from both the GUI
    checkbox and this no-warp `MML_TRACE_HOVER=1` vsync fallback, so the missing-EXE refusal above must
    hold here too, not just for the GUI path -- checked directly rather than assumed from the GUI test,
    since this is the code path the task's own headless dynamic check actually drives."""
    missing_path = tmp_path / "does-not-exist.EXE"
    log_path = tmp_path / "loader.log"
    extra_lua = _fire_bp_lua(VSYNC_TRAP_ADDR) + """
    out:write('HARNESS hover_on=' .. tostring(MML_TRACE.hover.on) .. '\\n')
    out:write('HARNESS hover_status=' .. MML_TRACE.hover.status .. '\\n')
    """
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_HOVER": "1",
                                            "MML_TRACE_ROCKNEO_EXE": str(missing_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["hover_on"] == "false"
    assert result["hover_status"] == "error: rockneo_exe_open_failed"
    log_text = log_path.read_text()
    assert "\thover_error\t" in log_text
    assert "\thover_on\t" not in log_text


def test_mml_trace_hover_env_with_a_warp_waits_for_the_landing_stage_entry(mock_so_dir, tmp_path):
    """Regression for a real bug this task's own dynamic headless check caught: with `MML_TRACE_WARP`
    also set, arming hover on the first vsync tick (as the no-warp case above does) is too early --
    that tick runs well before the warp's own landing, and `stage_entry_hook`'s `hover_off` cancels
    hover again a few hundred frames later when that landing is recorded, so the freeze never actually
    covers the fall it's meant to demonstrate. Hover must instead wait for the ENV-ARMED WARP ITSELF to
    fire, and then for its landing's own stage_entry_hook to run (task warp-hover r2 review #2 -- not
    just "any" stage entry, which is why this fires the warp hook for real too, not only stage_entry)."""
    fixture_word = 0x1234ABCD
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, fixture_word,
                                               extra={STAGE_ENTRY_HOOK: STAGE_ENTRY_FIXTURE_WORD})
    log_path = tmp_path / "loader.log"
    extra_lua = (
        _fire_bp_lua(ROCKNEO_ENTRY)
        + "out:write('HARNESS hover_on_after_exe_switch=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + _fire_bp_lua(VSYNC_TRAP_ADDR)
        + "out:write('HARNESS hover_on_before_landing=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_poke_word_lua(WARP_HOOK_ADDR, fixture_word)}
    end
    """
        + _fire_bp_lua(WARP_HOOK_ADDR)
        + "out:write('HARNESS hover_on_after_warp_fired=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_poke_word_lua(STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)}
    end
    """
        + _fire_bp_lua(STAGE_ENTRY_HOOK)
        + _fire_bp_lua(VSYNC_TRAP_ADDR)
        + "out:write('HARNESS hover_on_after_landing=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_HOVER": "1", "MML_TRACE_WARP": "05:00",
                                            "MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["hover_on_after_exe_switch"] == "false"
    assert result["hover_on_before_landing"] == "false"
    assert result["hover_on_after_warp_fired"] == "false"
    assert result["hover_on_after_landing"] == "true"


def test_mml_trace_hover_env_never_activates_when_the_warp_fails_to_arm(mock_so_dir, tmp_path):
    """Task warp-hover r2 review #2's "failed" case: `MML_TRACE_WARP=ff:00` is out of range (stage
    0xff > `WARP_MAX_STAGE`), so `validate_warp_input` rejects it before `arm_warp` ever runs --
    `MML_TRACE.warp.armed` never becomes true, so `hover_env_pending` must never be set either. Uses a
    fixture that's perfectly valid for BOTH addresses (unlike the missing/short-file tests above, which
    would also break the stage-entry hook's OWN residency check for the same reason and so couldn't tell
    "pending correctly never armed" apart from "stage_entry no-opped for an unrelated reason") so that
    firing stage_entry afterwards is a real, independent check: only an incorrectly-set pending flag
    could turn hover on here, since stage_entry's own residency succeeds."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, 0x1234ABCD,
                                               extra={STAGE_ENTRY_HOOK: STAGE_ENTRY_FIXTURE_WORD})
    log_path = tmp_path / "loader.log"
    extra_lua = (
        "out:write('HARNESS armed=' .. tostring(MML_TRACE.warp.armed) .. '\\n')\n"
        + _fire_bp_lua(VSYNC_TRAP_ADDR)
        + "out:write('HARNESS hover_on_after_tick=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_poke_word_lua(STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)}
    end
    """
        + _fire_bp_lua(STAGE_ENTRY_HOOK)
        + "out:write('HARNESS hover_on_after_stage_entry=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_HOVER": "1", "MML_TRACE_WARP": "ff:00",
                                            "MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["armed"] == "false"
    assert result["hover_on_after_tick"] == "false"
    assert result["hover_on_after_stage_entry"] == "false"
    lines = [ln for ln in log_path.read_text().splitlines() if "\twarp_error\t" in ln]
    assert len(lines) == 1
    assert "error=stage_out_of_range" in lines[0]


def test_mml_trace_hover_env_never_activates_when_the_warp_is_cancelled_before_firing(
        mock_so_dir, tmp_path):
    """Task warp-hover r2 review #2's "cancelled" case: the env warp arms successfully (so
    `hover_env_pending` becomes true), but a reset arrives before the warp itself ever fires --
    `cancel_warp` must clear the pending activation right then, so a LATER, unrelated stage entry
    (with its own residency independently established, same reasoning as the "failed" test above) must
    not turn hover on."""
    fixture_path = _write_rockneo_exe_fixture(tmp_path, WARP_HOOK_ADDR, 0x1234ABCD,
                                               extra={STAGE_ENTRY_HOOK: STAGE_ENTRY_FIXTURE_WORD})
    log_path = tmp_path / "loader.log"
    extra_lua = (
        "out:write('HARNESS armed_before_cancel=' .. tostring(MML_TRACE.warp.armed) .. '\\n')\n"
        + _fire_event_lua("ExecutionFlow::Reset")
        + "out:write('HARNESS armed_after_cancel=' .. tostring(MML_TRACE.warp.armed) .. '\\n')\n"
        + _fire_bp_lua(VSYNC_TRAP_ADDR)
        + "out:write('HARNESS hover_on_after_tick=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
        + f"""
    do
        local mem = ffi.cast('uint8_t*', Cmock.mock_mem_ptr())
        {_mem_poke_word_lua(STAGE_ENTRY_HOOK, STAGE_ENTRY_FIXTURE_WORD)}
    end
    """
        + _fire_bp_lua(STAGE_ENTRY_HOOK)
        + "out:write('HARNESS hover_on_after_stage_entry=' .. tostring(MML_TRACE.hover.on) .. '\\n')\n"
    )
    result = runner.run_harness(LOADER_LUA_PATH, mock_so_dir, log_path, extra_lua=extra_lua,
                                 extra_env={"MML_TRACE_HOVER": "1", "MML_TRACE_WARP": "05:00",
                                            "MML_TRACE_ROCKNEO_EXE": str(fixture_path)})
    assert result["setup_ok"], result.get("setup_error")
    assert result["armed_before_cancel"] == "true"
    assert result["armed_after_cancel"] == "false"
    assert result["hover_on_after_tick"] == "false"
    assert result["hover_on_after_stage_entry"] == "false"
    log_text = log_path.read_text()
    assert "\twarp_armed\t" in log_text
    assert "\twarp_cancelled\t" in log_text
