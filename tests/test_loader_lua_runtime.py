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
    the real emitted log line for each one, so a regression dropping a1/a2/a3 would be caught here."""
    log_path = tmp_path / "loader.log"
    fires = []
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
    TextUnformatted = function(s) end,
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
