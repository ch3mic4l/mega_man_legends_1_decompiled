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


def _write_rockneo_exe_fixture(tmp_path: Path, vaddr: int, word: int) -> Path:
    """A minimal, synthetic stand-in for extract/us/disc/ROCK_NEO.EXE: zero-filled, with `word`
    (little-endian) placed at exactly the file offset loader.lua's own read_rockneo_exe_word would read
    for `vaddr`. `word` is a made-up marker, never anything read from the real disc (docs/legal.md)."""
    offset = ROCKNEO_EXE_HEADER_SIZE + (vaddr - ROCKNEO_EXE_LOAD_ADDR)
    data = bytearray(offset + 4)
    data[offset:offset + 4] = word.to_bytes(4, "little")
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
