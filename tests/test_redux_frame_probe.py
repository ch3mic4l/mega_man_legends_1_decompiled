"""redux/frame_probe.lua's scripted presses, run for real: the unmodified script under the installed libluajit-5.1 (python ctypes in a
child process, as tests/test_redux_ramhash.py does for the hash) with a mocked PCSX table written in Lua (memory and scratchpad buffers, a
recorded breakpoint table, the vsync listener, a pad that logs setOverride/clearOverride). A scenario is a string of steps: `T` one
arrival at the game's frame loop top, `V` one GPU::Vsync (SMOKE.frame counts up first), `C` one entry of Cd_request_finish. The child
prints every call the pad received with the vsync it came at, and the probe's press log lines.
"""
import ctypes
import ctypes.util
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
PROBE = ROOT / "redux" / "frame_probe.lua"
LIB = ctypes.util.find_library("luajit-5.1") or "libluajit-5.1.so.2"


def lua_available():
    try:
        ctypes.CDLL(LIB)
        return True
    except OSError:
        return False


pytestmark = pytest.mark.skipif(not lua_available(), reason="libluajit-5.1 is not installed")

SYMS = """return { Game_stage = 0x800AA000, Main_gp = 0x80097864, Main_entry = 0x80011C90, Loop_top = 0x80011CE8,
                   Cd_request_finish = 0x80012345, Frame_buf = 0x80098934 }"""

DRIVER = r"""
local ffi = require("ffi")
local mem = ffi.new("uint8_t[?]", 0x200000)
local scratch = ffi.new("uint8_t[?]", 0x400)
local rom = ffi.new("uint8_t[?]", 0x80000)
local regs = { GPR = { n = { gp = 0x80097864 }, r = {} }, pc = 0 }
local bps, listeners, ops = {}, {}, {}
local frame = 0
local BUTTON = { SELECT = 0, START = 3, UP = 4, RIGHT = 5, DOWN = 6, LEFT = 7, L2 = 8, R2 = 9, L1 = 10, R1 = 11, TRIANGLE = 12, CIRCLE = 13,
                 CROSS = 14, SQUARE = 15 }
local NAME = {}
for k, v in pairs(BUTTON) do NAME[v] = k end
PCSX = {
    getMemPtr = function() return mem end,
    getScratchPtr = function() return scratch end,
    getRomPtr = function() return rom end,
    getRegisters = function() return regs end,
    addBreakpoint = function(addr, kind, width, name, cb) if kind == "Exec" then bps[addr] = cb end return { addr = addr } end,
    Events = { createEventListener = function(name, cb) listeners[name] = cb return { name = name } end },
    SIO0 = { slots = { { pads = { {
        setOverride = function(b) ops[#ops + 1] = string.format("op frame=%d set %s", frame, NAME[b]) end,
        clearOverride = function(b) ops[#ops + 1] = string.format("op frame=%d clear %s", frame, NAME[b]) end,
    } } } } },
    CONSTS = { PAD = { BUTTON = BUTTON } },
    GPU = { takeScreenShot = function() error("no moment is taken in these scenarios") end },
}
MML_SMOKE = { frame = 0, finish = function() end,
              vsync_listener = function(cb) listeners["GPU::Vsync"] = cb end }
MML_SMOKE.finish = function() MML_SMOKE.on_finish() end
mem[0xAA000] = 0xff
ffi.cast("int16_t*", mem)[(0xB51B0 + 0x14) / 2] = -42
ffi.cast("int16_t*", mem)[(0xB51B0 + 0x6E) / 2] = -4
ffi.cast("int32_t*", mem)[(0xC1B10 + 0x1C) / 4] = 98765
mem[0xC1B10 + 0x51] = 6
mem[0xC1B10 + 0x52] = 4
mem[0xC1B10 + 0x53] = 5
mem[0xBE378 + math.floor(0x521 / 8)] = 0x40
local ok, err = pcall(dofile, os.getenv("MML_TEST_PROBE"))
if not ok then io.write("LOAD-ERROR ", tostring(err), "\n") return end
bps[0x80011C90]()
for step in string.gmatch(os.getenv("MML_TEST_STEPS"), ".") do
    if step == "T" then bps[0x80011CE8]()
    elseif step == "C" then bps[0x80012345]()
    elseif step == "V" then
        frame = frame + 1
        MML_SMOKE.frame = frame
        listeners["GPU::Vsync"]()
    end
end
for _, line in ipairs(ops) do io.write(line, "\n") end
for _, line in ipairs(MML_FRAME.press_log) do io.write(line, "\n") end
for i, e in ipairs(MML_FRAME.errors) do io.write("probe-error ", e, "\n") end
"""


def run_probe(tmp_path, steps, presses, moments="pass:999999", *, from_file=False, route=False):
    (tmp_path / "syms.lua").write_text(SYMS)
    (tmp_path / "out").mkdir(exist_ok=True)
    (tmp_path / "driver.lua").write_text(DRIVER)
    env = dict(os.environ, MML_FRAME_LOG=str(tmp_path / "frame.log"), MML_FRAME_OUT=str(tmp_path / "out"),
               MML_FRAME_SYMS=str(tmp_path / "syms.lua"), MML_FRAME_MOMENTS=moments,
               MML_TEST_PROBE=str(PROBE), MML_TEST_STEPS=steps)
    for key in ("MML_FRAME_PRESS", "MML_FRAME_PRESS_FILE"):
        env.pop(key, None)
    if route:
        env.update(MML_FRAME_ROUTE=str(PROBE.with_name("route_state.lua")), MML_FRAME_ROUTE_SAMPLES="1,3",
                   MML_FRAME_TRACE=str(tmp_path / "route.trace"))
    if from_file:
        script = tmp_path / "frame.press"
        script.write_text(presses)
        env["MML_FRAME_PRESS_FILE"] = str(script)
    else:
        env["MML_FRAME_PRESS"] = presses
    child = (
        "import ctypes, sys\n"
        f"L = ctypes.CDLL({LIB!r})\n"
        "L.luaL_newstate.restype = ctypes.c_void_p\n"
        "st = L.luaL_newstate(); L.luaL_openlibs(ctypes.c_void_p(st))\n"
        "L.luaL_loadfile.argtypes = [ctypes.c_void_p, ctypes.c_char_p]\n"
        "L.lua_pcall.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int]\n"
        "L.lua_tolstring.restype = ctypes.c_char_p; L.lua_tolstring.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p]\n"
        f"rc = L.luaL_loadfile(ctypes.c_void_p(st), {str(tmp_path / 'driver.lua').encode()!r})\n"
        "rc = rc or L.lua_pcall(ctypes.c_void_p(st), 0, 0, 0)\n"
        "if rc:\n"
        "    sys.stderr.write((L.lua_tolstring(ctypes.c_void_p(st), -1, None) or b'?').decode()); sys.exit(3)\n"
        "sys.stdout.flush()\n"
    )
    r = subprocess.run([sys.executable, "-c", child], capture_output=True, text=True, timeout=120, env=env)
    assert r.returncode == 0, r.stderr
    return r.stdout.splitlines()


def pad_ops(lines):
    """[(frame, 'set'|'clear', button)] the pad received"""
    out = []
    for line in lines:
        if line.startswith("op "):
            _, f, what, b = line.split()
            out.append((int(f.removeprefix("frame=")), what, b))
    return out


def press_events(lines):
    """[(k, 'down'|'up', pass)] from the probe's press log"""
    out = []
    for line in lines:
        w = line.split()
        if w[0] == "press":
            out.append((int(w[1]), w[4], int(w[5].removeprefix("pass="))))
    return out


def tv(n):
    return "TV" * n                       # one loop top per vsync, the fastest a pass can run


def test_route_observes_signed_state_and_stops_at_the_requested_top(tmp_path):
    lines = run_probe(tmp_path, "TVCTVTCVTV", "cd:1+1|START|1", "pass:3", route=True)
    assert press_events(lines) == [(1, "down", 2), (1, "up", 3)]
    assert not any(line.startswith(("LOAD-ERROR", "probe-error")) for line in lines)
    trace = (tmp_path / "route.trace").read_text().splitlines()
    assert [line for line in trace if line.startswith("T ")] == [
        "T 1 cd=0 since=0 stage=-1 win=0", "T 2 cd=1 since=1 stage=-1 win=0", "T 3 cd=1 since=2 stage=-1 win=0",
    ]
    states = [dict(kv.split("=") for kv in line.split()[1:]) for line in trace if line.startswith("S ")]
    assert [state["pass"] for state in states] == ["1", "3"]
    assert {key: states[1][key] for key in ("area", "chapter", "pending_chapter", "x", "hp", "zenny_raw", "flag521")} == {
        "area": "6", "chapter": "4", "pending_chapter": "5", "x": "-42", "hp": "-4", "zenny_raw": "98765", "flag521": "1",
    }
    assert trace[-1] == "E lines=6 tops=3 cds=1 pass=3"
    assert list((tmp_path / "out").iterdir()) == []


def test_one_press_is_set_at_the_vsync_after_its_top_and_cleared_hold_tops_later(tmp_path):
    lines = run_probe(tmp_path, tv(20), "pass:5|START|6")
    assert pad_ops(lines) == [(5, "set", "START"), (11, "clear", "START")]
    assert press_events(lines) == [(1, "down", 5), (1, "up", 11)]


def test_overlapping_presses_keep_a_shared_button_down_until_the_last_one_is_released(tmp_path):
    """START at pass 10 and again at pass 12, hold 6 each: the first press is released at pass 16, but the second holds START until pass 18
    (the PC ORs the masks: the button never comes up between)."""
    lines = run_probe(tmp_path, tv(30), "pass:10|START|6;pass:12|START|6")
    assert pad_ops(lines) == [(10, "set", "START"), (18, "clear", "START")]
    assert press_events(lines) == [(1, "down", 10), (2, "down", 12), (1, "up", 16), (2, "up", 18)]


def test_a_release_and_a_press_at_the_same_top_hand_the_button_over_without_a_gap(tmp_path):
    lines = run_probe(tmp_path, tv(30), "pass:10|START|6;pass:16|START|6")
    assert pad_ops(lines) == [(10, "set", "START"), (22, "clear", "START")]
    assert (1, "up", 16) in press_events(lines) and (2, "down", 16) in press_events(lines)


def test_only_the_shared_button_stays_when_a_chord_overlaps_a_single_press(tmp_path):
    lines = run_probe(tmp_path, tv(30), "pass:10|START|6;pass:12|START+CROSS|6")
    ops = pad_ops(lines)
    assert ops[0] == (10, "set", "START") and (12, "set", "CROSS") in ops
    assert sorted(o for o in ops if o[1] == "clear") == [(18, "clear", "CROSS"), (18, "clear", "START")]


def test_the_order_of_the_press_list_does_not_change_what_the_pad_gets(tmp_path):
    a = pad_ops(run_probe(tmp_path, tv(30), "pass:10|START|6;pass:12|START|6"))
    b = pad_ops(run_probe(tmp_path, tv(30), "pass:12|START|6;pass:10|START|6"))
    assert a == b


def test_the_pad_calls_wait_for_the_vsync_not_the_top(tmp_path):
    lines = run_probe(tmp_path, "TTTV" + "V", "pass:2|CROSS|4")      # fires at the second top; no vsync until the fourth step
    assert pad_ops(lines) == [(1, "set", "CROSS")]


def test_a_minimum_hold_is_a_four_frame_pad_use_at_the_fastest_pass_rate(tmp_path):
    """hold 4 with one top per vsync: down and up are applied 4 frames apart"""
    lines = run_probe(tmp_path, tv(20), "pass:5|START|4")
    ops = pad_ops(lines)
    assert ops == [(5, "set", "START"), (9, "clear", "START")] and ops[1][0] - ops[0][0] == 4


@pytest.mark.parametrize("hold", [1, 2, 3])
def test_a_short_hold_spanning_a_vsync_is_applied_at_its_original_length(tmp_path, hold):
    lines = run_probe(tmp_path, "TV" * 10, f"pass:5|START|{hold}")
    assert press_events(lines) == [(1, "down", 5), (1, "up", 5 + hold)]
    assert pad_ops(lines) == [(5, "set", "START"), (5 + hold, "clear", "START")]
    assert not any(line.startswith("probe-error") for line in lines)


def test_a_short_hold_without_an_intervening_vsync_fails_the_probe(tmp_path):
    lines = run_probe(tmp_path, "TV" * 4 + "TTTV", "pass:5|START|2")
    assert any(line.startswith("probe-error") and "expired before a vsync" in line for line in lines)


def test_a_long_press_file_preserves_ordinals_and_same_top_order(tmp_path):
    presses = ["pass:9000|CROSS|6"] * 9000 + ["cd:1+1|START|1", "pass:2|CROSS|2", "pass:3|START|2"]
    lines = run_probe(tmp_path, "TVCTVTVTVTV", ";".join(presses), from_file=True)
    assert press_events(lines) == [(9001, "down", 2), (9002, "down", 2),
                                   (9001, "up", 3), (9003, "down", 3),
                                   (9002, "up", 4), (9003, "up", 5)]
    assert not any(line.startswith("probe-error") for line in lines)


def test_a_cd_relative_press_counts_from_the_cd_event(tmp_path):
    lines = run_probe(tmp_path, "TV" * 3 + "C" + tv(10), "cd:1+2|START|4")
    assert press_events(lines) == [(1, "down", 5), (1, "up", 9)]
    assert pad_ops(lines)[0][1:] == ("set", "START")


CHORD = "SELECT+START+UP+RIGHT+DOWN+LEFT+L1+L2+R1+R2+TRIANGLE+CIRCLE+CROSS+SQUARE"


def test_a_chord_of_all_fourteen_buttons_is_pressed_and_released(tmp_path):
    """the longest chord (72 characters; the PC's --press takes it too, tests in pc_padtest): every button is set once and cleared once"""
    lines = run_probe(tmp_path, tv(20), f"pass:5|{CHORD}|6")
    ops = pad_ops(lines)
    assert sorted(b for f, w, b in ops if w == "set") == sorted(CHORD.split("+")) and {f for f, w, b in ops if w == "set"} == {5}
    assert sorted(b for f, w, b in ops if w == "clear") == sorted(CHORD.split("+")) and {f for f, w, b in ops if w == "clear"} == {11}
    assert any(l.startswith(f"press 1 pass:5 {CHORD} down pass=5 ") for l in lines), lines
