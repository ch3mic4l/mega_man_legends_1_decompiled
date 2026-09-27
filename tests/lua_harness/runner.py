"""Drives the REAL, unmodified `bin/pcsx-redux/src/core/pcsxffi.lua` and a loader script (normally
`tools/trace/loader.lua`, or a deliberately-mutated copy for the review r2 #1 regression check)
under the installed `libluajit-5.1.so.2`, via Python ctypes calling the standard Lua 5.1 C API
(`luaL_newstate`/`luaL_openlibs`/`luaL_loadstring`/`lua_pcall`/...) directly -- no separate `luajit`
binary is installed in this environment, but none is needed: the shared library exports the full
Lua/LuaJIT C API (verified with `nm -D`), and `ffi.load 'PCSX'` (pcsxffi.lua's own, unmodified line)
resolves against `mock_pcsx.c` (this directory) via `LD_LIBRARY_PATH`, exactly like Redux's real
build resolves its own native `PCSX` library -- nothing about pcsxffi.lua or loader.lua is patched
or stubbed to make this work.

Runs entirely in a subprocess (see `__main__` below) so a genuine crash in the hand-written C mock,
or a real (not just a caught Lua) VM panic, only takes down that child process, never pytest itself.
All test-visible communication happens two ways: (a) this module's own `HARNESS key=value` lines on
the child's stdout (registration/removal counts, per-breakpoint fire results), parsed by
`run_harness()`; (b) the actual `build/trace/loader.log`-style file the script under test writes via
plain Lua `io.open`/`:write` -- read directly off disk by the caller like any other log, no special
plumbing needed for that half.

Why a Lua *driver script* fires breakpoints, not raw Python ctypes calls into their C callback
pointers directly: LuaJIT's FFI callback mechanism can only safely propagate a Lua error back
through a chain of frames all belonging to the Lua/LuaJIT C API's own call/pcall machinery. Calling
`bp._invokercb(...)` straight from a Lua string that this module's single outer `lua_pcall` already
wraps keeps every frame in that chain on the Lua side; letting Python's ctypes/libffi trampoline
call such a pointer directly would put a non-Lua-aware frame in the middle of that chain, which is
exactly the unsafe case the LuaJIT manual warns about.
"""
import ctypes
import json
import os
import re
import subprocess
import sys
from pathlib import Path

THIS_DIR = Path(__file__).resolve().parent
ROOT = THIS_DIR.parents[1]
PCSXFFI_LUA = ROOT / "bin" / "pcsx-redux" / "src" / "core" / "pcsxffi.lua"
MOCK_C = THIS_DIR / "mock_pcsx.c"

LUA_MULTRET = -1


def compile_mock(build_dir: Path) -> Path:
    """Compiles mock_pcsx.c to a shared library under build_dir, reusing an up-to-date build."""
    build_dir.mkdir(parents=True, exist_ok=True)
    so_path = build_dir / "libPCSX.so"
    if so_path.exists() and so_path.stat().st_mtime >= MOCK_C.stat().st_mtime:
        return so_path
    subprocess.run(
        ["cc", "-shared", "-fPIC", "-O0", "-g", "-o", str(so_path), str(MOCK_C)],
        check=True, capture_output=True, text=True,
    )
    return so_path


def _sub_exact(pattern: str, repl: str, s: str, count: int) -> str:
    new_s, n = re.subn(re.escape(pattern), repl.replace("\\", "\\\\"), s, count=count)
    if n != count:
        raise AssertionError(f"expected {count} occurrence(s) of {pattern!r}, found {n} -- "
                              "tools/trace/loader.lua's shape has drifted; update this mutation")
    return new_s


def build_mutated_local_root_copy(loader_lua_path: Path) -> str:
    """Review r2 #1's mutation check: reconstruct the r1/r2 bug's exact shape from the CURRENT
    (fixed) loader.lua source -- a locally-rooted handle table, with the GC regression check run
    inline, synchronously, during setup (still on the stack, unable to catch anything) -- rather
    than hand-maintaining a second, drifting copy of the whole file.

    Simply reverting `MML_TRACE = {...}` to `local MML_TRACE = {...}` is NOT enough on its own: this
    script's own `run_gc_regression_check_once`, called from inside the permanently-anchored vsync
    breakpoint callback, would keep referencing (and so keep reachable) a merely-`local` MML_TRACE
    too, via that callback's upvalue chain -- masking the very bug this mutation needs to reproduce.
    So this also relocates that check's call site back out of any callback and inline into the
    setup chunk itself (still gated by the same one-shot guard, unchanged otherwise), exactly
    mirroring r1/r2's real, reviewed structure and timing."""
    s = loader_lua_path.read_text()
    s = _sub_exact(
        "MML_TRACE = { handles = {}, state = { frame_count = 0, gc_checked = false } }",
        "local ALL_HANDLES = {}\nlocal STATE = { frame_count = 0, gc_checked = false }", s, 1)
    s = _sub_exact(
        "local function keep(bp)\n"
        "    local handles = MML_TRACE.handles\n"
        "    handles[#handles + 1] = bp\n"
        "    return bp\n"
        "end",
        "local function keep(bp)\n"
        "    ALL_HANDLES[#ALL_HANDLES + 1] = bp\n"
        "    return bp\n"
        "end", s, 1)
    s = _sub_exact("    run_gc_regression_check_once()\n    local state = MML_TRACE.state\n",
                   "    local state = STATE\n", s, 1)
    s = _sub_exact('print("mml-trace: logging to ',
                    'run_gc_regression_check_once()\nprint("mml-trace: logging to ', s, 1)
    s = s.replace("MML_TRACE.state.frame_count", "STATE.frame_count")
    s = s.replace("MML_TRACE.state.gc_checked", "STATE.gc_checked")
    s = s.replace("MML_TRACE.handles", "ALL_HANDLES")
    # The marker window's own state (task loader-trace-marker item A.2) isn't part of the r1/r2
    # breakpoint-retention bug this mutation reproduces, but it's still rooted off the same global, so
    # it needs the same local-izing treatment purely to keep the mutated copy loadable.
    s = _sub_exact('MML_TRACE.marker = { seq = 0, name_buf = "", recent = {} }',
                   'local MARKER = { seq = 0, name_buf = "", recent = {} }', s, 1)
    s = s.replace("MML_TRACE.marker_error", "MARKER_ERROR_STATE")
    s = s.replace("MML_TRACE.marker", "MARKER")
    # Same local-izing treatment for the stage-warp state (task warp r1) -- also rooted off the same
    # global, also just needed to keep the mutated copy loadable, not part of the r1/r2 bug itself.
    s = _sub_exact(
        'MML_TRACE.warp = { armed = false, stage = nil, area = nil, status = "idle", fired_frame = nil,\n'
        '                    error = nil, stage_text = "05", area_text = "00" }',
        'local WARP = { armed = false, stage = nil, area = nil, status = "idle", fired_frame = nil,\n'
        '               error = nil, stage_text = "05", area_text = "00" }', s, 1)
    s = s.replace("MML_TRACE.warp", "WARP")
    # Same local-izing treatment for the hover state (task warp-hover r1) -- also rooted off the same
    # global, also just needed to keep the mutated copy loadable, not part of the r1/r2 bug itself.
    s = _sub_exact(
        'MML_TRACE.hover = { on = false, x = 0, y = 0, z = 0, step_text = tostring(HOVER_DEFAULT_STEP),\n'
        '                     status = "idle" }',
        'local HOVER = { on = false, x = 0, y = 0, z = 0, step_text = tostring(HOVER_DEFAULT_STEP),\n'
        '                 status = "idle" }', s, 1)
    s = s.replace("MML_TRACE.hover", "HOVER")
    if (re.search(r"MML_TRACE\.(handles|state|marker|marker_error|warp|hover)", s)
            or re.search(r"^MML_TRACE\s*=", s, re.MULTILINE)):
        raise AssertionError("leftover MML_TRACE reference after mutation -- loader.lua has drifted")
    if "run_gc_regression_check_once()" not in s:
        raise AssertionError("lost the relocated GC-check call site")
    return s


def _lua_quote(s: str) -> str:
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def _lua_value(v) -> str:
    """Serializes a plain Python bool/int/float/str for use in a Lua table-literal, for the mocked
    event payload tables `_build_driver_lua`'s `event_fires` passes to a listener callback (see
    `PCSX.Events.createEventListener` below): the only payload shapes `tools/trace/loader.lua`'s own
    listeners actually read (`ev.hard`, or nothing at all for `SaveStateLoaded`)."""
    if isinstance(v, bool):
        return "true" if v else "false"
    if isinstance(v, (int, float)):
        return repr(v)
    if isinstance(v, str):
        return _lua_quote(v)
    raise TypeError(f"unsupported event payload value type: {type(v)!r}")


def _lua_table_literal(d: dict) -> str:
    if not d:
        return "{}"
    return "{ " + ", ".join(f"{k} = {_lua_value(v)}" for k, v in d.items()) + " }"


def _build_driver_lua(script_path: Path, gpr_sets: list, fires: list, event_fires: list = None,
                       extra_lua: str = None) -> str:
    event_fires = event_fires or []
    lines = [
        "ffi = require('ffi')",
        "io.stdout:setvbuf('line')",
        "ffi.cdef[[",
        "typedef struct { char opaque[?]; } LuaFile;",
        "typedef struct { char opaque[?]; } LuaSlice;",
        "]]",
        f"dofile({_lua_quote(str(PCSXFFI_LUA))})",
        # `PCSX.Events` (bin/pcsx-redux/src/core/eventslua.cc's `open_events`) is registered from C++
        # during Redux's own core emulator setup, never from pcsxffi.lua itself (grepped: pcsxffi.lua
        # has no "Events" reference at all) -- so this ctypes harness, which only loads pcsxffi.lua
        # plus the mock native shim, has to supply its own minimal stand-in for the real script's
        # `PCSX.Events.createEventListener(name, fn)` calls to even reach `dofile` below without
        # erroring. This mock keeps every registered `fn` in a plain global table keyed by event name
        # (`_G.__mock_event_listeners`), which `event_fires` below reads back to invoke them -- it
        # does not attempt to model the real handle's GC-driven teardown (`_proxy`/`__gc`/`remove`);
        # that shape only needs to be present enough that `tools/trace/loader.lua`'s own `keep(...)`
        # wrapping and this harness's post-GC handle-count checks don't error on it.
        "_G.__mock_event_listener_count = 0",
        "PCSX.Events = { createEventListener = function(name, fn)",
        "    _G.__mock_event_listeners = _G.__mock_event_listeners or {}",
        "    local list = _G.__mock_event_listeners[name]",
        "    if not list then list = {}; _G.__mock_event_listeners[name] = list end",
        "    list[#list + 1] = fn",
        "    _G.__mock_event_listener_count = _G.__mock_event_listener_count + 1",
        "    return { _proxy = {}, remove = function() end }",
        "end }",
        "ffi.cdef[[",
        "int mock_bp_registered_count(void);",
        "int mock_bp_removed_count(void);",
        "int mock_quit_called(void);",
        "void mock_set_cycles(uint64_t c);",
        "void* mock_bp_by_address(uint32_t address);",
        "void mock_set_gpr(int index, uint32_t value);",
        # `breakpointEnabled` is already part of pcsxffi.lua's own cdef (its `C`, not this module's
        # `Cmock`, so it's not otherwise reachable from a test's extra_lua) -- redeclared here against
        # the SAME loaded `PCSX` library so a test can assert a breakpoint's actual enabled state, not
        # just that it exists (task warp r2 review #2: direct `_invokercb` calls bypass whatever
        # scheduling would normally check that flag, so a test must check it independently).
        "bool breakpointEnabled(void* bp);",
        # Exposes the mock's backing RAM buffer so a test can poke/read pending bytes directly, the
        # same buffer `getMemPtr()` (pcsxffi.lua's own cdef) hands to loader.lua's own `ram_off`-masked
        # accessors -- task warp r2 review #2's RAM-write assertions.
        "uint8_t* mock_mem_ptr(void);",
        "]]",
        "local Cmock = ffi.load('PCSX')",
        f"dofile({_lua_quote(str(script_path))})",
        "collectgarbage('collect')",
        "collectgarbage('collect')",
        "local out = io.stdout",
        "local handles = (MML_TRACE and MML_TRACE.handles) or {}",
        "out:write('HARNESS mml_trace_present=' .. tostring(MML_TRACE ~= nil) .. '\\n')",
        "out:write('HARNESS handles_count=' .. #handles .. '\\n')",
        "out:write('HARNESS registered=' .. tonumber(Cmock.mock_bp_registered_count()) .. '\\n')",
        "out:write('HARNESS event_listeners_registered=' .. "
        "tostring(_G.__mock_event_listener_count or 0) .. '\\n')",
        "out:write('HARNESS removed_after_collect=' .. "
        "tonumber(Cmock.mock_bp_removed_count()) .. '\\n')",
        "out:write('HARNESS quit_called=' .. tostring(Cmock.mock_quit_called() ~= 0) .. '\\n')",
    ]
    for g in gpr_sets:
        lines.append(f"Cmock.mock_set_gpr({int(g['index'])}, {int(g['value']) & 0xffffffff})")
    for f in fires:
        name = f["name"]
        addr = int(f["address"])
        width = int(f.get("width", 4))
        for g in f.get("gpr_sets", []):
            lines.append(f"Cmock.mock_set_gpr({int(g['index'])}, {int(g['value']) & 0xffffffff})")
        lines.append("do")
        lines.append(f"  local slot = Cmock.mock_bp_by_address({addr})")
        lines.append("  if slot == nil then")
        lines.append(f"    out:write('HARNESS fire:{name}:found=false\\n')")
        lines.append("  else")
        lines.append("    local target_wrapper = ffi.cast('Breakpoint*', slot)")
        lines.append("    local target = nil")
        lines.append("    for _, bp in ipairs(handles) do")
        lines.append("      if bp._wrapper == target_wrapper then target = bp end")
        lines.append("    end")
        lines.append("    if target == nil then")
        lines.append(f"      out:write('HARNESS fire:{name}:found=false\\n')")
        lines.append("    else")
        lines.append(f"      out:write('HARNESS fire:{name}:found=true\\n')")
        # task warp-hover r2 review #1: a disabled breakpoint never fires on real hardware, but a
        # direct `_invokercb` call bypasses whatever scheduling would normally check that -- so this
        # has to check `breakpointEnabled` itself and skip the call when it's false, or a test can
        # "fire" a breakpoint that would never actually fire for real (exactly how a real bug, hover's
        # stage-entry auto-off silently never enabling on an attach-mid-game, went undetected).
        lines.append(f"      local enabled = Cmock.breakpointEnabled(slot)")
        lines.append(f"      out:write('HARNESS fire:{name}:enabled=' .. tostring(enabled) .. '\\n')")
        lines.append("      if enabled then")
        lines.append(
            f"        local ok, err = pcall(function() target._invokercb({addr}, {width}, '') end)")
        lines.append(f"        out:write('HARNESS fire:{name}:ok=' .. tostring(ok) .. '\\n')")
        lines.append("        if not ok then")
        lines.append(
            f"          out:write('HARNESS fire:{name}:error=' .. tostring(err):gsub('\\n', ' ') "
            "..  '\\n')")
        lines.append("        end")
        lines.append("      end")
        lines.append("    end")
        lines.append("  end")
        lines.append("end")
    for ev in event_fires:
        name = ev["name"]
        event_name = ev["event"]
        payload = _lua_table_literal(ev.get("payload", {}))
        lines.append("do")
        lines.append(f"  local list = (_G.__mock_event_listeners or {{}})[{_lua_quote(event_name)}]")
        lines.append("  if not list or #list == 0 then")
        lines.append(f"    out:write('HARNESS event:{name}:found=false\\n')")
        lines.append("  else")
        lines.append(f"    out:write('HARNESS event:{name}:found=true\\n')")
        lines.append(f"    local payload = {payload}")
        lines.append("    for _, fn in ipairs(list) do")
        lines.append("      local ok, err = pcall(fn, payload)")
        lines.append(f"      out:write('HARNESS event:{name}:ok=' .. tostring(ok) .. '\\n')")
        lines.append("      if not ok then")
        lines.append(
            f"        out:write('HARNESS event:{name}:error=' .. tostring(err):gsub('\\n', ' ') "
            "..  '\\n')")
        lines.append("      end")
        lines.append("    end")
        lines.append("  end")
        lines.append("end")
    if extra_lua:
        # A raw, test-authored Lua chunk (task loader-trace-marker item D: driving `DrawImguiFrame`
        # with a mocked `imgui`, and a mocked save-state-loaded listener call) -- run last, with `out`,
        # `handles`, `Cmock` and the script's own globals (`MML_TRACE`, `DrawImguiFrame`, ...) already
        # in scope. Each such test builds its own scenario-specific mock and HARNESS lines directly,
        # rather than this module trying to model every possible imgui interaction generically.
        lines.append(extra_lua)
    lines.append("out:write('HARNESS DONE\\n')")
    return "\n".join(lines)


def _run_in_process(script_path: Path, gpr_sets: list, fires: list, event_fires: list = None,
                     extra_lua: str = None) -> dict:
    lua = ctypes.CDLL("libluajit-5.1.so.2")
    lua.luaL_newstate.restype = ctypes.c_void_p
    lua.luaL_newstate.argtypes = []
    lua.luaL_openlibs.argtypes = [ctypes.c_void_p]
    lua.luaL_openlibs.restype = None
    lua.luaL_loadstring.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    lua.luaL_loadstring.restype = ctypes.c_int
    lua.lua_pcall.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int, ctypes.c_int]
    lua.lua_pcall.restype = ctypes.c_int
    lua.lua_tolstring.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p]
    lua.lua_tolstring.restype = ctypes.c_char_p
    lua.lua_settop.argtypes = [ctypes.c_void_p, ctypes.c_int]
    lua.lua_settop.restype = None

    L = lua.luaL_newstate()
    if not L:
        return {"setup_ok": False, "setup_error": "luaL_newstate failed"}
    lua.luaL_openlibs(L)

    code = _build_driver_lua(script_path, gpr_sets, fires, event_fires, extra_lua).encode("utf-8")
    rc = lua.luaL_loadstring(L, code)
    if rc == 0:
        rc = lua.lua_pcall(L, 0, LUA_MULTRET, 0)
    if rc != 0:
        msg = lua.lua_tolstring(L, -1, None)
        lua.lua_settop(L, -2)
        return {"setup_ok": False,
                "setup_error": (msg or b"<no message>").decode("utf-8", "replace")}
    return {"setup_ok": True}


def _parse_harness_lines(stdout: str) -> dict:
    result = {"fires": {}, "events": {}}
    for line in stdout.splitlines():
        if not line.startswith("HARNESS "):
            continue
        rest = line[len("HARNESS "):]
        if rest == "DONE":
            continue
        if rest.startswith("fire:"):
            _, name, kv = rest.split(":", 2)
            k, v = kv.split("=", 1)
            result["fires"].setdefault(name, {})[k] = v
            continue
        if rest.startswith("event:"):
            _, name, kv = rest.split(":", 2)
            k, v = kv.split("=", 1)
            result["events"].setdefault(name, {})[k] = v
            continue
        k, v = rest.split("=", 1)
        result[k] = v
    return result


def run_harness(script_path: Path, mock_so_dir: Path, log_path: Path, gpr_sets=None, fires=None,
                event_fires=None, extra_lua=None, extra_env=None, timeout=30) -> dict:
    """Runs the harness subprocess against `script_path` (a loader.lua, real or mutated), returning
    a dict merging the setup outcome, HARNESS-line fields (mml_trace_present, handles_count,
    registered, removed_after_collect, quit_called), per-fire results keyed by name (`fires`), and
    per-mocked-event-listener results keyed by name (`events`, see `event_fires`: each entry is
    `{"name": <test label>, "event": <PCSX.Events name>, "payload": {...}}`, invoking every listener
    the script registered for that event name via this module's own `PCSX.Events` mock). `extra_lua`
    is an optional raw Lua chunk run last, in scope of the script's own globals (see
    `_build_driver_lua`'s own comment) -- for scenarios (mocked `imgui`, calling `DrawImguiFrame`
    directly) too specific to model generically."""
    gpr_sets = gpr_sets or []
    fires = fires or []
    event_fires = event_fires or []
    spec = {"script_path": str(script_path), "gpr_sets": gpr_sets, "fires": fires,
            "event_fires": event_fires, "extra_lua": extra_lua}
    env = dict(os.environ)
    env["LD_LIBRARY_PATH"] = str(mock_so_dir) + os.pathsep + env.get("LD_LIBRARY_PATH", "")
    env["MML_TRACE_LOG"] = str(log_path)
    env["MML_TRACE_MAX_FRAMES"] = "1"
    if extra_env:
        env.update(extra_env)
    proc = subprocess.run(
        [sys.executable, str(THIS_DIR / "runner.py"), json.dumps(spec)],
        cwd=str(ROOT), env=env, capture_output=True, text=True, timeout=timeout,
    )
    result = {"returncode": proc.returncode, "stdout": proc.stdout, "stderr": proc.stderr}
    if proc.returncode != 0:
        result["setup_ok"] = False
        result["setup_error"] = f"child exited {proc.returncode}: {proc.stderr[-2000:]}"
        result["fires"] = {}
        result["events"] = {}
        return result
    parsed = _parse_harness_lines(proc.stdout)
    result.update(parsed)
    result.setdefault("setup_ok", True)
    return result


if __name__ == "__main__":
    spec = json.loads(sys.argv[1])
    out = _run_in_process(Path(spec["script_path"]), spec["gpr_sets"], spec["fires"],
                           spec.get("event_fires"), spec.get("extra_lua"))
    if not out.get("setup_ok", False):
        sys.stderr.write("HARNESS setup_ok=false\n")
        sys.stderr.write("HARNESS setup_error=" + out.get("setup_error", "") + "\n")
        sys.exit(1)
    sys.exit(0)
