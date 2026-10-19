"""redux/vsync_rotate.lua, run for real under libluajit with a mocked event bus that leaks the way Redux's does (m7-jevtools, item 4).

Redux's createListener (src/core/eventslua.cc) runs every event on the listener's own coroutine and never pops the two values it pushes, so a
GPU::Vsync listener dies of "stack overflow" after ~32,750 events (LuaJIT's LUAI_MAXSTACK is 65,500 slots). The mock charges two slots per event per
listener and raises the same message at the limit; the helper must keep every listener far from it, call the registered functions in their order at every
event, and only ever rotate from outside an event.
"""
import ctypes
import ctypes.util
import os
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
HELPER = ROOT / "redux" / "vsync_rotate.lua"
LIB = ctypes.util.find_library("luajit-5.1") or "libluajit-5.1.so.2"


def lua_available():
    try:
        ctypes.CDLL(LIB)
        return True
    except OSError:
        return False


pytestmark = pytest.mark.skipif(not lua_available(), reason="libluajit-5.1 is not installed")

DRIVER = r"""
local MAXSTACK = 65500
local listeners, in_event, worst = {}, false, 0
PCSX = { Events = { createEventListener = function(name, cb)
    assert(name == "GPU::Vsync")
    local l = { cb = cb, slots = 0, alive = true }
    listeners[#listeners + 1] = l
    return { remove = function()
        assert(not in_event, "a listener was removed inside an event")
        l.alive = false
        for i, x in ipairs(listeners) do if x == l then table.remove(listeners, i) break end end
    end }
end } }
local function fire()
    in_event = true
    local snapshot = {}
    for i, l in ipairs(listeners) do snapshot[i] = l end
    for _, l in ipairs(snapshot) do
        l.slots = l.slots + 2                       -- Redux leaves the listener table and the info table on the coroutine's stack
        if l.slots > MAXSTACK then in_event = false error("stack overflow") end
        worst = math.max(worst, l.slots)
        l.cb()
    end
    in_event = false
end
local EVENTS, ROTATE = tonumber(os.getenv("MML_TEST_EVENTS")), os.getenv("MML_TEST_PLAIN") == nil
MML_SMOKE = {}
local calls = { 0, 0 }
local order_ok = true
local last
if ROTATE then
    dofile(os.getenv("MML_TEST_HELPER"))(MML_SMOKE)
    MML_SMOKE.vsync_listener(function() calls[1] = calls[1] + 1 last = 1 end)
    MML_SMOKE.vsync_listener(function() calls[2] = calls[2] + 1 if last ~= 1 then order_ok = false end end)
else
    PCSX.Events.createEventListener("GPU::Vsync", function() calls[1] = calls[1] + 1 end)
end
local died_at
for n = 1, EVENTS do
    local ok, err = pcall(fire)
    if not ok then died_at = n print("died", n, err) break end
    if ROTATE and n % 3 == 0 then MML_SMOKE.vsync_rotate() end       -- a breakpoint handler: the game's frame loop top
end
print("calls", calls[1], "calls2", calls[2], "order_ok", tostring(order_ok), "worst", worst, "listeners", #listeners,
      "rotations", ROTATE and MML_SMOKE.vsync_rotations or 0, "died_at", tostring(died_at))
"""


def run(tmp_path, events, plain=False, rotate_every=None):
    (tmp_path / "driver.lua").write_text(DRIVER)
    env = dict(os.environ, MML_TEST_EVENTS=str(events), MML_TEST_HELPER=str(HELPER))
    if plain:
        env["MML_TEST_PLAIN"] = "1"
    if rotate_every:
        env["MML_SMOKE_VSYNC_ROTATE"] = str(rotate_every)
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
    assert r.returncode == 0, r.stderr + r.stdout
    return r.stdout.splitlines()


def summary(lines):
    words = lines[-1].split()
    return {words[i]: words[i + 1] for i in range(0, len(words) - 1, 2)}


def test_a_plain_listener_dies_of_stack_overflow_at_the_leak_limit(tmp_path):
    lines = run(tmp_path, 40000, plain=True)
    assert lines[0].split()[:2] == ["died", "32751"] and lines[0].endswith("stack overflow"), lines
    assert summary(lines)["calls"] == "32750"


def test_the_rotated_listeners_run_every_event_in_order_and_stay_far_from_the_limit(tmp_path):
    s = summary(run(tmp_path, 100000))
    assert s["died_at"] == "nil" and s["calls"] == s["calls2"] == "100000" and s["order_ok"] == "true"
    assert int(s["worst"]) <= 2 * (8192 + 2), s                  # rotated within a couple of events of the threshold (the loop top is every 3rd event)
    assert s["listeners"] == "2" and int(s["rotations"]) >= 11


def test_the_threshold_comes_from_the_environment(tmp_path):
    s = summary(run(tmp_path, 3000, rotate_every=100))
    assert s["died_at"] == "nil" and s["calls"] == "3000" and int(s["worst"]) <= 2 * 103 and int(s["rotations"]) >= 28


def test_boot_smoke_and_the_jev_probe_register_their_vsync_listeners_through_the_helper():
    for name in ("boot_smoke.lua", "jev_probe.lua"):
        text = (ROOT / "redux" / name).read_text()
        assert 'createEventListener("GPU::Vsync"' not in text, name
    assert "vsync_listener(" in (ROOT / "redux" / "jev_probe.lua").read_text()
    smoke = (ROOT / "redux" / "boot_smoke.lua").read_text()
    assert "vsync_rotate.lua" in smoke and "S.vsync_rotate()" in smoke and "S.vsync_listener(function()" in smoke
