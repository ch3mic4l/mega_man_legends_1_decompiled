"""Static guard for tools/trace/loader.lua (review r1 #1 / r2 #1, P1): every `PCSX.addBreakpoint(...)`
call must be wrapped in `keep(...)`, which roots the handle in a table that survives the setup
chunk's own `dofile` returning. A bare, unwrapped call's return value has no other live reference
once the installing statement finishes, so LuaJIT is free to garbage-collect it mid-run and silently
drop that breakpoint (Redux's own `__gc` finalizer on the breakpoint proxy, `src/core/pcsxffi.lua`).

This is a cheap, no-Lua-execution defense-in-depth check: it cannot prove the *runtime* behavior on
its own (that's `tests/test_loader_lua_runtime.py`, which drives this exact file, unmodified, under
the installed `libluajit-5.1.so.2` via ctypes -- see that file's own module docstring), but it does
stop this exact discard pattern from being silently reintroduced by a future edit."""
import re
from pathlib import Path

LOADER_LUA_PATH = Path(__file__).resolve().parents[1] / "tools" / "trace" / "loader.lua"


def _find_unwrapped(text, call_prefix):
    bad = []
    for m in re.finditer(re.escape(call_prefix), text):
        # Walk backwards over whitespace/identifier chars to see what immediately precedes the call.
        start = m.start()
        prefix = text[max(0, start - 16):start]
        if not re.search(r"keep\(\s*$", prefix):
            line_no = text.count("\n", 0, start) + 1
            bad.append(line_no)
    return bad


def test_every_addbreakpoint_call_is_wrapped_in_keep():
    text = LOADER_LUA_PATH.read_text()
    bad = _find_unwrapped(text, "PCSX.addBreakpoint(")
    assert not bad, f"PCSX.addBreakpoint call(s) not wrapped in keep(...) at line(s): {bad}"


def test_every_createeventlistener_call_is_wrapped_in_keep():
    """Task loader-trace-marker item A.3/A.4: `PCSX.Events.createEventListener(...)`'s returned handle
    is discarded the same way an unwrapped `addBreakpoint` handle is (see this file's own module
    docstring and `tools/trace/loader.lua`'s save-state/reset listener comment) -- same defense-in-
    depth, same static check."""
    text = LOADER_LUA_PATH.read_text()
    bad = _find_unwrapped(text, "PCSX.Events.createEventListener(")
    assert not bad, f"createEventListener call(s) not wrapped in keep(...) at line(s): {bad}"


def test_handle_root_is_a_real_global_and_keep_appends_to_it():
    """Review r2 #1: a `local` root (even one named `ALL_HANDLES`/`MML_TRACE`) dies the instant
    `dofile` returns to its caller, since nothing else references it. The fix must be a genuine
    global (no `local` keyword) -- globals live in `_G`, itself always a GC root."""
    text = LOADER_LUA_PATH.read_text()
    assert re.search(r"^MML_TRACE\s*=\s*\{", text, re.MULTILINE), \
        "expected a top-level global `MML_TRACE = { handles = ..., ... }` (no `local`) rooting " \
        "every breakpoint handle"
    assert not re.search(r"^local\s+MML_TRACE\b", text, re.MULTILINE), \
        "MML_TRACE must be a real global, not `local` -- a local root doesn't survive dofile returning"
    assert re.search(r"handles\[#handles\s*\+\s*1\]\s*=\s*bp", text), \
        "expected keep(bp) to append bp into MML_TRACE.handles"


def test_forced_gc_regression_check_is_present():
    text = LOADER_LUA_PATH.read_text()
    assert text.count('collectgarbage("collect")') >= 2, \
        "expected at least two forced collectgarbage(\"collect\") passes (review #1's own repro used two)"
    assert "_wrapper" in text, \
        "expected the regression check to assert each kept handle's _wrapper is still non-null"
