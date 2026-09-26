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
    assert result["handles_count"] == result["registered"]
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
