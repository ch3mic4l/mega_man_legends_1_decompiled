#!/usr/bin/env python3
"""Measure the original libcd in PCSX-Redux (docs/pc-port/cd-layer.md, "CD layer", "Measured record"; M6 task 9, part 3).

    .venv/bin/python tools/pc/redux_libcd.py [--exe main|logo ...] [--cue build/us/MML.cue] [--out build/pc/libcd]
                                             [--only CASE ...] [--timeout S] [--redux PATH] [--list] [--cycles] [--full] [--raw]

The library is a black box here: a stub of ours (tools/pc/redux/libcd_stub.S, assembled under build/) is put into RAM after the
game's own crt0 has run (`-exe` of the built LOGO.EXE or ROCK_NEO.EXE, byte-identical to the originals, with a disc image in
the drive: `-iso`), and calls the game's own libcd functions with chosen arguments. redux/libcd_probe.lua records, per call,
the CPU stores to and loads from the CD controller's four ports (0x1F801800..3, with the controller's register index and the cycle
counter), the callbacks the library makes (the interrupt number and the result bytes it passes), the return values and cycle
counts, the memory the case asked to see, and where the bytes `CdGetSector` delivered lie in the raw image (offsets and lengths
only). This tool prints those facts, one line per step with times in model ticks (`--cycles`: CPU cycles; `--full`: one line per event;
`--raw`: every port access), and keeps the raw log under --out. `--only CASE` runs the named cases (and the init steps). Nothing is read from
the library's code, no sector data is printed, and nothing the tool writes leaves build/.

A run passes only with its evidence: every planned step logged under its own identity with its calls and returns paired, the
controller port accesses and interrupts the steps that send commands must show (response interrupts incl. the second ones, INT2, with
the response bytes read through port 1; a SeekP/Init and the CdSync(0) that waits for it are one pair, the INT2 may come in either; the volume
stores; takes located in the image where a case's facts name a sector), every planned memory look present whole, every callback entered and left (entry and end paired, nested ones last-in first-out), the
callbacks and the data takes the control steps must show, the instrumentation control (`ctl_ports`: stores and loads the CPU is known to
make, response FIFO loads included) seen exactly, and the final `done` marker. A missing observation is a FAIL with the raw log kept; a
measured difference is a result, not a failure. A selection (`--only`) whose steps need a callback that no step before them installed
is refused (exit 2) before Redux starts: the library drops its callbacks at CdInit and CdReset.

Exit status: 0 the run completed, 1 the run failed (a CPU exception, a timeout, a Lua error, missing evidence), 2 setup error (a missing
tool or file, an unusable --out or scratch directory, an output that is a symbolic link or has another hard link), 128+n a
terminating signal n.
"""
import argparse
import os
import re
import shutil
import stat
import statistics
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))
import buildpath  # noqa: E402
import psxexe  # noqa: E402
import smoke  # noqa: E402

REDUX = ROOT / "bin" / "pcsx-redux" / "pcsx-redux"
LUA = ROOT / "redux" / "libcd_probe.lua"
STUB_S = ROOT / "tools" / "pc" / "redux" / "libcd_stub.S"
STUB_LD = ROOT / "tools" / "pc" / "redux" / "libcd_stub.ld"
BUILD = ROOT / "build"
DEFAULT_OUT = BUILD / "pc" / "libcd"
SCRATCH_PARENT = BUILD / "pc" / "libcd-work"
DEFAULT_CUE = BUILD / "us" / "MML.cue"

# the EXE under test: (built EXE, its ELF, the function crt0 calls, where the stub takes over)
EXES = {
    "main": (BUILD / "us" / "ROCK_NEO.EXE", BUILD / "us" / "main.elf", "Game_run_frame_loop"),
    "logo": (BUILD / "us" / "SLUS_006.03", BUILD / "us" / "logo.elf", "Logo_main"),
}
STUB_SYMBOLS = ("mailbox", "_start", "sync_point", "call_point", "ret_point", "idle_point", "finished_spin",
                "cb_sync_entry", "cb_ready_entry", "take_done", "cb_sync_exit", "cb_ready_exit", "cc_call_point", "cc_ret_point",
                "cc_sync_point", "ctl_ports")
CYCLES_PER_SECOND = 33_868_800
TICK = CYCLES_PER_SECOND / 9000          # one model tick (1/9000 s) in CPU cycles
# the part of RAM the cases use for buffers: below the stub (0x801E0000), above anything crt0 and the libraries use
DATA = 0x801C0000


class SetupError(Exception):
    pass


# --- the log -------------------------------------------------------------------------------------------------------

class StepLog:
    """One step of a plan as the probe logged it. `events` is [(kind, t, payload)] in log order: kind pw / pr (payload
    (off, idx, value or None, pc)), cbsync / cbready (payload (intr, result bytes)), take (payload dict), take-hdr. `calls` is
    [(call t, ret value, cycles, ret t)]. `mem` {tag: (addr, bytes)}, `st0` the count of reads of port 0, `idle_t`."""

    def __init__(self, case, tag, fn, args, repeat, gap, delay):
        self.case, self.tag, self.fn, self.args = case, tag, fn, args
        self.repeat, self.gap, self.delay = repeat, gap, delay
        self.events = []
        self.calls = []
        self.mem = {}
        self.st0 = None
        self.idle_t = None

    @property
    def t0(self):
        return self.calls[0][0] if self.calls else None


def parse_log(text):
    """[StepLog] from the probe's log text; ValueError on a line it does not know (a changed log format is an error, not
    something to skip)."""
    steps, case, cur = [], None, None
    pending_call = None
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        kind, _, rest = line.partition(" ")
        if kind == "case":
            case = rest
        elif kind == "step":
            m = re.fullmatch(r"(\S+) fn=([0-9a-f]{8}) args=((?:[0-9a-f]{8},){3}[0-9a-f]{8}) repeat=(\d+) gap=(\d+) delay=(\d+)", rest)
            if not m:
                raise ValueError(f"bad step line: {line!r}")
            cur = StepLog(case, m.group(1), int(m.group(2), 16), [int(a, 16) for a in m.group(3).split(",")],
                          int(m.group(4)), int(m.group(5)), int(m.group(6)))
            steps.append(cur)
            pending_call = None
        elif kind == "call":
            m = re.fullmatch(r"(\d+) t=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad call line: {line!r}")
            if pending_call is not None:
                raise ValueError(f"a call without its return before: {line!r}")
            pending_call = int(m.group(2))
        elif kind == "ret":
            m = re.fullmatch(r"(\d+) ([0-9a-f]{8}) cycles=(-?\d+) at=(\d+)", rest)
            if cur is None or pending_call is None or not m:
                raise ValueError(f"bad ret line: {line!r}")
            cur.calls.append((pending_call, int(m.group(2), 16), int(m.group(3)), int(m.group(4))))
            pending_call = None
        elif kind in ("pw", "pr"):
            m = re.fullmatch(r"([0-3]) idx=([0-3?]) ([0-9a-f]{2}|\?) pc=([0-9a-f]{8}) t=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad {kind} line: {line!r}")
            val = None if m.group(3) == "?" else int(m.group(3), 16)
            idx = None if m.group(2) == "?" else int(m.group(2))
            cur.events.append((kind, int(m.group(5)), (int(m.group(1)), idx, val, int(m.group(4), 16))))
        elif kind in ("cbsync", "cbready"):
            m = re.fullmatch(r"(\d+) ([0-9a-f]{14}|-{14}|[0-9a-f]{16}) t=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad {kind} line: {line!r}")
            res = bytes.fromhex(m.group(2)) if "-" not in m.group(2) else b""
            cur.events.append((kind, int(m.group(3)), (int(m.group(1)), res)))
        elif kind == "take":
            m = re.fullmatch(r"(\d+) words=(\d+) t=(\d+) found=(\S+) touched=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad take line: {line!r}")
            found = m.group(4)
            fm = re.fullmatch(r"(-?\d+)@(\d+)/(\d+)", found)
            info = dict(k=int(m.group(1)), words=int(m.group(2)), touched=int(m.group(5)), found=found,
                        delta=int(fm.group(1)) if fm else None, off=int(fm.group(2)) if fm else None,
                        length=int(fm.group(3)) if fm else None)
            cur.events.append(("take", int(m.group(3)), info))
        elif kind == "cbend":
            m = re.fullmatch(r"(sync|ready) t=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad cbend line: {line!r}")
            cur.events.append(("cbend", int(m.group(2)), m.group(1)))
        elif kind == "ccsync":
            m = re.fullmatch(r"([0-9a-f]{8}) t=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad ccsync line: {line!r}")
            cur.events.append(("ccsync", int(m.group(2)), int(m.group(1), 16)))
        elif kind == "ccall":
            m = re.fullmatch(r"(sync|ready) fn=([0-9a-f]{8}) cmd=([0-9a-f]{2}) t=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad ccall line: {line!r}")
            cur.events.append(("ccall", int(m.group(4)), dict(kind=m.group(1), fn=int(m.group(2), 16), cmd=int(m.group(3), 16))))
        elif kind == "cret":
            m = re.fullmatch(r"([0-9a-f]{8}) cycles=(-?\d+) t=(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad cret line: {line!r}")
            cur.events.append(("cret", int(m.group(3)), dict(value=int(m.group(1), 16), cycles=int(m.group(2)))))
        elif kind == "take-hdr":
            m = re.fullmatch(r"(\d+) ([0-9a-f]{2}):([0-9a-f]{2}):([0-9a-f]{2}) mode=(\d+) sub=(\d+),(\d+),(\d+),(\d+)", rest)
            if cur is None or not m:
                raise ValueError(f"bad take-hdr line: {line!r}")
            cur.events.append(("take-hdr", None, dict(k=int(m.group(1)), msf=tuple(int(m.group(i), 16) for i in (2, 3, 4)),
                                                      mode=int(m.group(5)), sub=tuple(int(m.group(i)) for i in (6, 7, 8, 9)))))
        elif kind == "st0":
            if cur is None:
                raise ValueError(f"st0 outside a step: {line!r}")
            cur.st0 = int(rest)
        elif kind == "mem":
            m = re.fullmatch(r"(\S+) ([0-9a-f]{8}) ((?:[0-9a-f]{2})*)", rest)
            if not m or cur is None:
                raise ValueError(f"bad mem line: {line!r}")
            cur.mem[m.group(1)] = (int(m.group(2), 16), bytes.fromhex(m.group(3)))
        elif kind == "idle":
            m = re.fullmatch(r"t=(\d+)", rest)
            if not m or cur is None:
                raise ValueError(f"bad idle line: {line!r}")
            if pending_call is not None:
                raise ValueError(f"the step went idle with a call that never returned: {line!r}")
            cur.idle_t = int(m.group(1))
        elif kind == "done":
            pass
        else:
            raise ValueError(f"unknown log line: {line!r}")
    return steps


def has_done_marker(text):
    """The probe's last line is `done` (the plan was finished and the result written by the same code)."""
    lines = [ln.strip() for ln in text.splitlines() if ln.strip()]
    return bool(lines) and lines[-1] == "done"


# --- building and running ------------------------------------------------------------------------------------------

def build_stub(workdir):
    """Assemble and link the stub. Returns (flat image path, {symbol: address})."""
    for tool in ("mipsel-linux-gnu-as", "mipsel-linux-gnu-ld"):
        if shutil.which(tool) is None:
            raise SetupError(f"{tool} not found (apt: binutils-mipsel-linux-gnu)")
    obj, elf, flat = workdir / "stub.o", workdir / "stub.elf", workdir / "stub.bin"
    for cmd in (["mipsel-linux-gnu-as", "-march=r3000", "-no-pad-sections", "-o", str(obj), str(STUB_S)],
                ["mipsel-linux-gnu-ld", "-T", str(STUB_LD), "-o", str(elf), str(obj)]):
        r = subprocess.run(cmd, capture_output=True, text=True)
        if r.returncode != 0:
            raise SetupError(f"{cmd[0]} failed: {r.stderr.strip()}")
    _, load, payload = psxexe.read_elf(elf)
    flat.write_bytes(payload)
    by_name = {n: a for n, a, _, _ in smoke.elf_symbols(elf)}
    missing = [s for s in STUB_SYMBOLS if s not in by_name]
    if missing:
        raise SetupError("symbol(s) missing from the stub: " + ", ".join(missing))
    syms = {s: by_name[s] for s in STUB_SYMBOLS}
    syms["load"] = load
    return flat, syms


def lua_string(s):
    return '"' + str(s).replace("\\", "\\\\").replace('"', '\\"') + '"'


def lua_value(v):
    if v is None:
        return "nil"
    if v is True:
        return "true"
    if v is False:
        return "false"
    return str(v)


def plan_lua(flat, syms, hook, take_fn, log_path, image, steps, cdsync=0):
    """The Lua chunk the probe reads: stub image and symbols, the hook address, the log path, the image and the steps (dicts with
    case, tag, fn, args, delay, repeat, gap, stop, pre [(addr, bytes)], look [(tag, addr, len)], take, window, hdr, fill, cbctl)."""
    out = ["return {",
           f"  stub = {lua_string(flat)}, load = {syms['load']}, start = {syms['_start']}, mailbox = {syms['mailbox']},",
           f"  sync_point = {syms['sync_point']}, call_point = {syms['call_point']}, ret_point = {syms['ret_point']}, idle_point = {syms['idle_point']},",
           f"  finished_spin = {syms['finished_spin']}, cb_sync = {syms['cb_sync_entry']}, cb_ready = {syms['cb_ready_entry']}, take_done = {syms['take_done']},",
           f"  cb_sync_exit = {syms['cb_sync_exit']}, cb_ready_exit = {syms['cb_ready_exit']}, cc_call = {syms['cc_call_point']},",
           f"  cc_ret = {syms['cc_ret_point']}, cc_sync = {syms['cc_sync_point']}, cdsync = {cdsync},",
           f"  hook = {hook}, take_fn = {take_fn}, log = {lua_string(log_path)}, image = {lua_string(image)},",
           "  steps = {"]
    for st in steps:
        pre = ", ".join(f"{{addr = {a}, hex = {lua_string(bytes(b).hex())}}}" for a, b in st.get("pre", ()))
        look = ", ".join(f"{{tag = {lua_string(t)}, addr = {a}, len = {n}}}" for t, a, n in st.get("look", ()))
        fill = ", ".join(f"{{addr = {a}, len = {n}}}" for a, n in st.get("fill", ()))
        args = ", ".join(str(a & 0xFFFFFFFF) for a in st.get("args", ()))
        fields = [f"case = {lua_string(st['case'])}", f"tag = {lua_string(st['tag'])}", f"fn = {st['fn']}", f"args = {{{args}}}",
                  f"delay = {st.get('delay', 0)}", f"repeat_n = {st.get('repeat', 1)}", f"gap = {st.get('gap', 0)}",
                  f"stop = {lua_value(bool(st.get('stop')))}", f"pre = {{{pre}}}", f"look = {{{look}}}", f"fill = {{{fill}}}"]
        take = st.get("take")
        if take is False:
            fields.append("take = false")
        elif take:
            end_ = f", end_ = {take[4]}" if len(take) > 4 and take[4] else ""
            fields.append(f"take = {{dst = {take[0]}, words = {take[1]}, advance = {lua_value(bool(take[2]))}, words2 = {take[3] if len(take) > 3 else 0}{end_}}}")
        cc = st.get("cbctl")
        if cc:
            fields.append(f"cbctl = {{mask = {cc['mask']}, fn = {cc['fn']}, cmd = {cc['cmd']}, param = {cc.get('param', 0)}, "
                          f"result = {cc.get('result', 0)}, skip = {cc.get('skip', 0)}, presync = {lua_value(bool(cc.get('presync')))}}}")
        win = st.get("window")
        if win is False:
            fields.append("window = false")
        elif win:
            fields.append(f"window = {{{win[0]}, {win[1]}}}")
        if st.get("hdr") is not None:
            fields.append(f"hdr = {lua_value(bool(st['hdr']))}")
        out.append("    {" + ", ".join(fields) + "},")
    out += ["  },", "}", ""]
    return "\n".join(out)


def redux_command(redux, exe, cue, script, memcards):
    return ["nice", "-n", "10", str(redux), "-no-ui", "-lua_stdout", "-interpreter", "-softgpu", "-debugger",
            "-memcard1", str(memcards[0]), "-memcard2", str(memcards[1]),
            "-iso", str(cue), "-exe", str(exe), "-run", "-dofile", str(script)]


def under_build(path, what):
    """The absolute path of an output, which must lie under build/ **by its own spelling**: no `..` component and no symbolic link
    among the existing components from build/ down (`buildpath.under_build`, shared by every runner; lstat before anything is
    resolved). Missing components are fine. Returns the lexical path."""
    return buildpath.under_build(path, what, build=BUILD, error=SetupError)


def check_output_file(path, what="the log"):
    """An existing `path` must be a plain file with one hard link (`buildpath.check_output_file` with this tool's SetupError)."""
    buildpath.check_output_file(path, what, SetupError)


def write_output_file(path, text, what="the log"):
    """Writes `text` to `path`, replacing it, without following a link and with the descriptor checked
    (`buildpath.write_output_file` with this tool's SetupError)."""
    buildpath.write_output_file(path, text, what, SetupError)


def publish_output_file(path, text, what="the result"):
    """Publishes `text` as `path` all or nothing: `path` is checked first (a plain file with one hard link, or missing; no link
    followed), the text goes to a fresh temporary file in the same directory (created exclusively, never a name that exists),
    is flushed and fsync'd, and only then renamed over `path`. A failure at any step removes the temporary file and leaves what
    `path` held before untouched (never a partial file); a hard-linked `path` is refused before anything is written. The rename
    replaces the directory entry, so a second name of the old file keeps its contents."""
    check_output_file(path, what)
    path = Path(path)
    tmp = None
    try:
        fd, tmp = tempfile.mkstemp(prefix=path.name + ".", suffix=".tmp", dir=path.parent)
        try:
            os.fchmod(fd, 0o644)
            data = text.encode()
            while data:
                data = data[os.write(fd, data):]
            os.fsync(fd)
        finally:
            os.close(fd)
        os.replace(tmp, path)
        tmp = None
    except OSError as e:
        raise SetupError(f"{what} {path}: {e.strerror or e}") from e
    finally:
        if tmp is not None:
            try:
                os.unlink(tmp)
            except OSError:
                pass


def cue_bin(cue):
    """The BIN file a one-file cue names."""
    m = re.search(r'^\s*FILE\s+"([^"]+)"', Path(cue).read_text(), re.M)
    if not m:
        raise SetupError(f"{cue}: no FILE line")
    p = (Path(cue).parent / m.group(1)).resolve()
    if not p.is_file():
        raise SetupError(f"{p} is missing (the BIN of {cue})")
    return p


def run_plan(redux, exe_key, cue, steps, work, timeout, log=None):
    """Run `steps` (built by `make_steps`, whose `fn` fields and string arguments are symbol names) against the EXE `exe_key`
    with the image `cue` in the drive. Returns (ok, message, [StepLog], the BIOS Redux says it loaded)."""
    try:
        return _run_plan(redux, exe_key, cue, steps, work, timeout, log)
    except OSError as e:
        raise SetupError(f"{e.filename or work}: {e.strerror or e}") from e
    except smoke.SetupError as e:
        raise SetupError(str(e)) from e


REQUIRED_SYMBOLS = ("CdGetSector", "CdSync")


def _run_plan(redux, exe_key, cue, steps, work, timeout, log):
    exe, elf, hook_name = EXES[exe_key]
    for p in (exe, elf, Path(cue)):
        if not p.is_file():
            raise SetupError(f"{p} is missing: run `make` (and `make disc` for the default image) first")
    image = cue_bin(cue)
    symbols = {n: a for n, a, _, _ in smoke.elf_symbols(elf)}
    for name in (hook_name, *REQUIRED_SYMBOLS):
        if name not in symbols:
            raise SetupError(f"{elf}: no symbol {name}")
    flat, syms = build_stub(work)

    def addr_of(x):
        if isinstance(x, str):
            if x in syms:
                return syms[x]
            if x in symbols:
                return symbols[x]
            raise SetupError(f"no symbol {x} (the stub or {elf})")
        return x

    resolved = []
    for st in steps:
        st = dict(st)
        if st.get("exes") and exe_key not in st["exes"]:
            continue
        st["fname"] = st["fn"] if isinstance(st["fn"], str) else None
        st["fn"] = addr_of(st["fn"])
        st["args"] = [addr_of(a) for a in st.get("args", ())]
        if st.get("cbctl"):
            st["cbctl"] = dict(st["cbctl"], fn=addr_of(st["cbctl"]["fn"]))
        resolved.append(st)
    probe_log = work / "probe.log"
    if "CdSync" not in symbols:
        raise SetupError(f"{elf}: no symbol CdSync")
    (work / "plan.lua").write_text(plan_lua(flat, syms, symbols[hook_name], symbols["CdGetSector"], probe_log, image, resolved,
                                            cdsync=symbols["CdSync"]))
    result = work / "result.txt"
    env = dict(os.environ, MML_LIBCD_PLAN=str(work / "plan.lua"), MML_LIBCD_RESULT=str(result))
    cmd = redux_command(redux, exe, cue, LUA, (work / "mc1.mcd", work / "mc2.mcd"))
    run = smoke.run_group(cmd, cwd=work, env=env, timeout=timeout, log=log)
    bios = run.bios
    text = result.read_text().strip() if result.is_file() else ""
    raw = probe_log.read_text() if probe_log.is_file() else ""
    try:
        logs = parse_log(raw)
        malformed = None
    except ValueError as e:
        logs, malformed = [], str(e)
    if run.exception:
        return False, f"Redux reported a CPU exception: {run.exception.strip()}", logs, bios
    if text.startswith("PASS") and run.returncode == 0:
        if malformed:
            return False, f"the probe said {text} but its log does not parse: {malformed}", logs, bios
        problems = validate(resolved, logs, raw, text)
        if problems:
            more = f" (+{len(problems) - 3} more)" if len(problems) > 3 else ""
            return False, f"the probe said {text} but the evidence is incomplete: " + "; ".join(problems[:3]) + more, logs, bios
        return True, text, logs, bios
    if run.timed_out:
        return False, f"wall-clock timeout of {timeout:g} s after {len(logs)} of {len(resolved)} steps ({text or 'no result'})", logs, bios
    return False, f"Redux stopped after {len(logs)} of {len(resolved)} steps (status {run.returncode}): {text or 'no result'}", logs, bios


def callback_pairing(step):
    """[problem]: every callback the library made (`cbsync`/`cbready`, its entry) must end (`cbend` of the same kind, in last-in
    first-out order, so a callback nested in another ends first) and none ends that never began. The ends are what the callback
    order cases measure against: a missing one leaves the order unknown."""
    stack, out = [], []
    for kind, _, p in step.events:
        if kind in ("cbsync", "cbready"):
            stack.append(kind[2:])
        elif kind == "cbend":
            if not stack:
                out.append(f"a callback end ({p}) with no callback entry before it")
            elif stack[-1] != p:
                out.append(f"a {p} callback ends while the callback open is a {stack[-1]} one")
                stack.pop()
            else:
                stack.pop()
    if stack:
        out.append(f"{len(stack)} callback entr{'y' if len(stack) == 1 else 'ies'} ({', '.join(stack)}) without an end")
    return out


def plan_problems(plan):
    """[problem]: a step of the plan that needs a callback the plan itself has not installed by then (a library call that resets the
    library drops them: CdInit and both CdReset, `docs/pc-port.md`, Q4). Steps needing the sync callback: those that expect `cbsync` or
    make a call from it (`cbctl` mask 2), the ready callback: `cbready`, `takes`, `int1` or a `cbctl` mask 1. A selected case runs after the
    init steps and the controls always run, so what a case leaves must not matter to them."""
    sync = ready = False
    out = []
    for i, st in enumerate(plan, 1):
        who = f"step {i} ({st['case']}/{st['tag']})"
        ex = st.get("expect") or {}
        cc = st.get("cbctl") or {}
        if (ex.get("cbsync") or (cc.get("mask", 0) & 2)) and not sync:
            out.append(f"{who}: needs the sync callback, which no step has installed since the library was last reset")
        if (ex.get("cbready") or ex.get("takes") or ex.get("int1") or (cc.get("mask", 0) & 1)) and not ready:
            out.append(f"{who}: needs the ready callback, which no step has installed since the library was last reset")
        name = st["fn"] if isinstance(st["fn"], str) else st.get("fname")
        args = st.get("args") or ()
        if name == "CdSyncCallback":
            sync = bool(args and args[0])
        elif name == "CdReadyCallback":
            ready = bool(args and args[0])
        elif name in ("CdInit", "CdReset"):
            sync = ready = False
    return out


def validate(plan, logs, raw, text):
    """The evidence a PASS needs, as a list of problems (empty: the run is complete). `plan` is the resolved steps the probe was
    given, `logs` what it logged, `raw` the log text, `text` the result line. A step that was sent but whose calls, returns,
    controller accesses, interrupts or callbacks are missing makes the run a FAIL; the *values* seen are never judged here."""
    problems = []
    m = re.fullmatch(r"PASS steps=(\d+)", text)
    if not m or int(m.group(1)) != len(plan):
        problems.append(f"result line {text!r} does not say PASS steps={len(plan)}")
    if not has_done_marker(raw):
        problems.append("no final `done` marker in the log")
    if len(logs) != len(plan):
        problems.append(f"{len(logs)} of {len(plan)} steps logged")
    all_events = []
    for i, (p, st) in enumerate(zip(plan, logs)):
        who = f"step {i + 1} ({st.case}/{st.tag})"
        want = (p["case"], p["tag"], p["fn"], ([a & 0xFFFFFFFF for a in p.get("args", ())] + [0] * 4)[:4])    # the stub passes four
        if (st.case, st.tag, st.fn, st.args) != want:
            problems.append(f"{who}: the log's identity {(st.case, st.tag, hex(st.fn), [hex(a) for a in st.args])} is not the plan's {(want[0], want[1], hex(want[2]), [hex(a) for a in want[3]])}")
            continue
        n = max(p.get("repeat", 1), 1)
        if not (1 <= len(st.calls) <= n) or (len(st.calls) != n and not p.get("stop")):
            problems.append(f"{who}: {len(st.calls)} calls logged, {n} planned")
        if st.idle_t is None:
            problems.append(f"{who}: no idle line (the step never finished)")
        if st.st0 is None:
            problems.append(f"{who}: no status-port read count")
        ex = p.get("expect") or {}
        cmds = [c for _, c, _ in commands(st)]
        ints = interrupts(st)
        kinds = [k for k, _, _ in st.events]
        if "commands" in ex and cmds[:len(ex["commands"])] != list(ex["commands"]):
            problems.append(f"{who}: commands {hexs(cmds)} sent, expected to start with {hexs(ex['commands'])}")
        if "has_commands" in ex and any(c not in cmds for c in ex["has_commands"]):
            problems.append(f"{who}: commands {hexs(cmds)} sent, expected {hexs(ex['has_commands'])} among them")
        if ex.get("ints") and len([1 for _, n_, _ in ints if n_ in (3, 5)]) < ex["ints"]:
            problems.append(f"{who}: {len(ints)} interrupts seen, a response (INT3/INT5) expected after the command")
        if ex.get("cbsync") and kinds.count("cbsync") < ex["cbsync"]:
            problems.append(f"{who}: {kinds.count('cbsync')} sync callbacks seen, {ex['cbsync']} expected")
        if ex.get("cbready") and kinds.count("cbready") < ex["cbready"]:
            problems.append(f"{who}: {kinds.count('cbready')} ready callbacks seen, {ex['cbready']} expected")
        if ex.get("int2") and len([1 for _, n_, _ in ints if n_ == 2]) < ex["int2"]:
            problems.append(f"{who}: {len([1 for _, n_, _ in ints if n_ == 2])} INT2 seen, {ex['int2']} expected (a second response)")
        if ex.get("ints") or ex.get("int2") or ex.get("pair"):
            # the response FIFO is read for every response interrupt: at least one byte, its value recovered
            bare = [n_ for _, n_, b in ints if n_ in (2, 3, 5) and (not b or any(v is None for v in b))]
            if bare:
                problems.append(f"{who}: {len(bare)} response interrupt(s) (INT{bare[0]}...) without a response byte read through port 1")
        if ex.get("int5") and len([1 for _, n_, _ in ints if n_ == 5]) < ex["int5"]:
            problems.append(f"{who}: {len([1 for _, n_, _ in ints if n_ == 5])} INT5 seen, {ex['int5']} expected (the error response of the read)")
        if ex.get("ready5") and len([1 for _, k_, i_, _ in callbacks(st) if k_ == "ready" and i_ == 5]) < ex["ready5"]:
            problems.append(f"{who}: {len([1 for _, k_, i_, _ in callbacks(st) if k_ == 'ready' and i_ == 5])} ready callbacks with interrupt 5 seen, {ex['ready5']} expected")
        if ex.get("int1") and len([1 for _, n_, _ in ints if n_ == 1]) < ex["int1"]:
            problems.append(f"{who}: fewer than {ex['int1']} INT1 seen")
        if ex.get("takes") and kinds.count("take") < ex["takes"]:
            problems.append(f"{who}: {kinds.count('take')} data takes seen, {ex['takes']} expected")
        blind = len([1 for k, _, p_ in st.events if k in ("cbsync", "cbready") and not p_[1]])
        if blind:
            problems.append(f"{who}: {blind} callback(s) logged without their result bytes")
        if any(k == "take" and not p_["touched"] for k, _, p_ in st.events):
            problems.append(f"{who}: a data take that touched no byte of its buffer (the library delivered nothing)")
        located = len([1 for k, _, p_ in st.events if k == "take" and p_["delta"] is not None])
        if ex.get("located") and located < ex["located"]:
            problems.append(f"{who}: {located} data takes located in the image, {ex['located']} expected")
        if ex.get("hdrs") and kinds.count("take-hdr") < ex["hdrs"]:
            problems.append(f"{who}: {kinds.count('take-hdr')} sector headers read, {ex['hdrs']} expected")
        # a store counts as evidence with its register index and its byte recovered (`?`: not recovered, the value itself is never judged)
        nvol = len([1 for w in volume_writes(st) if w[3] is not None])
        if ex.get("vol") and nvol < ex["vol"]:
            problems.append(f"{who}: {nvol} volume register stores with a recovered byte seen ({len(volume_writes(st))} stores), {ex['vol']} expected")
        nparams = len([1 for k, _, p_ in st.events if k == "pw" and p_[0] == 2 and p_[1] == 0 and p_[2] is not None])
        if ex.get("params") and nparams < ex["params"]:
            problems.append(f"{who}: {nparams} parameter bytes with a recovered value written to the controller, {ex['params']} expected")
        if ex.get("ident"):
            # a delivered sector is identified by its header (`take-hdr`, whole-sector takes) or by where its bytes lie in the image; one that
            # a payload-only take cannot place (`ambiguous`: its bytes match more than one place) is stated, not missing: `none` (no match
            # at all) and `outside-ram` are no identification
            lost = [p_["found"] for k, _, p_ in st.events if k == "take" and p_["found"] in ("none", "outside-ram")]
            if lost:
                problems.append(f"{who}: {len(lost)} data take(s) with no sector identification (found={lost[0]}; located or stated ambiguous expected)")
        if ex.get("cc_sync") and kinds.count("ccsync") < ex["cc_sync"]:
            problems.append(f"{who}: {kinds.count('ccsync')} CdSync calls from a callback seen, {ex['cc_sync']} expected")
        if ex.get("resp8") and not any(n_ in (3, 5) and len(b) >= 8 and all(v is not None for v in b) for _, n_, b in ints):
            problems.append(f"{who}: no 8-byte response (INT3/INT5, all values recovered) seen")
        for tag_, addr_, len_ in p.get("look", ()):
            got = st.mem.get(tag_)
            if got is None:
                problems.append(f"{who}: the planned look at {tag_!r} ({addr_:#x}, {len_} bytes) is not in the log")
            elif got[0] != addr_ or len(got[1]) != len_:
                problems.append(f"{who}: the look at {tag_!r} is {len(got[1])} bytes at {got[0]:#x}, planned {len_} bytes at {addr_:#x}")
        if ex.get("cc_calls") and kinds.count("ccall") != ex["cc_calls"]:
            problems.append(f"{who}: {kinds.count('ccall')} callback calls seen, {ex['cc_calls']} expected")
        if kinds.count("ccall") != kinds.count("cret"):
            problems.append(f"{who}: {kinds.count('ccall')} callback calls but {kinds.count('cret')} returns")
        problems += [f"{who}: {m}" for m in callback_pairing(st)]
        if "ports" in ex:
            stores = [(p_[0], p_[2]) for k, _, p_ in st.events if k == "pw"]
            loads3 = [p_ for k, _, p_ in st.events if k == "pr" and p_[0] == 3]
            if st.st0 != ex["ports"]["status_reads"]:
                problems.append(f"{who}: {st.st0} status-port reads seen, {ex['ports']['status_reads']} made")
            if stores != [(0, v) for v in ex["ports"]["index_stores"]]:
                problems.append(f"{who}: port stores {stores} seen, {[(0, v) for v in ex['ports']['index_stores']]} made")
            if len(loads3) != ex["ports"]["loads3"] or any(p_[2] is None for p_ in loads3):
                problems.append(f"{who}: {len(loads3)} loads of port 3 seen (values recovered: {sum(p_[2] is not None for p_ in loads3)}), {ex['ports']['loads3']} made")
            loads1 = [p_ for k, _, p_ in st.events if k == "pr" and p_[0] == 1 and p_[1] == 1]
            if len(loads1) != ex["ports"]["loads1"] or any(p_[2] is None for p_ in loads1):
                problems.append(f"{who}: {len(loads1)} loads of the response FIFO (port 1, index 1) seen (values recovered: {sum(p_[2] is not None for p_ in loads1)}), {ex['ports']['loads1']} made")
        all_events += st.events
    # a command and the wait for it are one measurement: the second response (INT2) may come in either step
    groups = {}
    for p, st in zip(plan, logs):
        key = (p.get("expect") or {}).get("pair")
        if key:
            groups.setdefault(key, []).append((p, st))
    for key, members in groups.items():
        want = max((p.get("expect") or {}).get("pair_int2", 0) for p, _ in members)
        have = sum(len([1 for _, n_, _ in interrupts(st) if n_ == 2]) for _, st in members)
        if have < want:
            problems.append(f"{key}: {have} INT2 seen across the command and its wait, {want} expected (a second response)")
        want_cb = max((p.get("expect") or {}).get("pair_cbsync", 0) for p, _ in members)
        have_cb = sum(len([1 for k, _, _ in st.events if k == "cbsync"]) for _, st in members)
        if have_cb < want_cb:
            problems.append(f"{key}: {have_cb} sync callbacks seen across the command and its wait, {want_cb} expected (the callback at the last response)")
    kinds_all = {k for k, _, _ in all_events}
    for needed in ("pw", "pr", "cbsync", "cbready", "take"):
        if needed not in kinds_all:
            problems.append(f"no `{needed}` event anywhere in the run")
    return problems


# --- the cases -----------------------------------------------------------------------------------------------------

def call(case, tag, fn, *args, delay=0, repeat=1, gap=0, stop=False, pre=(), look=(), take=None, window=None, hdr=None, fill=(), exes=None,
         cbctl=None, expect=None):
    """One step. `expect` is what the *plan* requires the log to show whatever the library does (see `validate`): commands sent,
    interrupts, callbacks, takes. `cbctl` makes a callback of the stub call the library itself (the stub's cc_run)."""
    tag = re.sub(r"[\s()]", "", tag)
    return dict(case=case, tag=tag, fn=fn, args=list(args), delay=delay, repeat=repeat, gap=gap, stop=stop, pre=list(pre),
                look=list(look), take=take, window=window, hdr=hdr, fill=list(fill), exes=exes, cbctl=cbctl, expect=expect)


def bcd(n):
    return ((n // 10) << 4) | (n % 10)


def msf(lba):
    """The three BCD bytes (MM, SS, FF) of a Setloc parameter for the sector at `lba` (the 150-sector pregap added)."""
    a = lba + 150
    return bytes([bcd(a // 4500), bcd(a // 75 % 60), bcd(a % 75)])


PARAM = DATA + 0x100          # a parameter block
RES = DATA + 0x200            # a result buffer, filled with 0xA5 before the call
RES2 = DATA + 0x240
PARAM2 = DATA + 0x180        # the parameter block of the call a callback makes
RING = DATA + 0x1000          # destination of CdGetSector
FILL = 0xA5


READ_CMDS = (0x06, 0x1B)


def first_sector_cycles(md):
    """About when a read's first sector is due after its INT3 (measured: 2 sector periods, 225,792 cycles each at 2x, double at 1x)."""
    return 2 * (225_792 if md & 0x80 else 451_584)


def sector_due(md, cycles):
    """The plan expects INT1 and a ready callback from a read that is given `cycles` after its command: at least 20 % past the time its first
    sector is due, so a delivered sector is not a matter of a few cycles."""
    return dict(int1=1, cbready=1) if cycles * 5 >= first_sector_cycles(md) * 6 else {}


def ctl(case, tag, cmd, param=None, fn="CdControl", **kw):
    """CdControl/CdControlB(cmd, param, result): the parameter bytes in PARAM, the result buffer filled with 0xA5, the result shown.
    The plan requires the command byte among those written to the controller's port and a response interrupt; a read that is given time for its
    first sector (more than 1.2 million cycles) must show an INT1 and a ready callback."""
    pre = [(PARAM, bytes(param))] if param is not None else []
    expect = dict(has_commands=[cmd], ints=1)
    if cmd in READ_CMDS and kw.get("delay", 0) * 8 >= 1_200_000:
        expect.update(int1=1, cbready=1)
    if cmd == PAUSE and kw.get("delay", 0) * 8 >= 20_000:
        expect.update(int2=1)       # its second response comes about 7000 cycles after the first
    if cmd in (SEEKP, READN, READS) and param is not None:
        expect.update(commands=[SETLOC, cmd], ints=2)       # CdControl(SeekP|ReadN|ReadS, pos) sends the Setloc, then the command: two first responses
    if cmd == GETLOCP:
        expect.update(resp8=1)      # its answer is 8 bytes
    if param is not None:
        expect.update(params=len(param))        # the parameter bytes were written to the controller (their values are the plan's)
    expect.update(kw.pop("expect", None) or {})
    fill = [(RES, 16)] + list(kw.pop("fill", ()))
    look = [("result", RES, 8)] + list(kw.pop("look", ()))
    return call(case, tag, fn, cmd, PARAM if param is not None else 0, RES, pre=pre, fill=fill, look=look, expect=expect, **kw)


def sync(case, tag, mode=1, **kw):
    return call(case, tag, "CdSync", mode, RES, fill=[(RES, 16)], look=[("result", RES, 8)], **kw)


GETSTAT, SETLOC, READN, PAUSE, INIT, SETMODE, SETFILTER, GETLOCP, SEEKP, READS = 0x01, 0x02, 0x06, 0x09, 0x0A, 0x0E, 0x0D, 0x11, 0x16, 0x1B
DEMUTE = 0x0C
VOL_STORES = 5       # CdInit / CdReset(1) / CdMix: ATV0..ATV3 and the apply store


def reset_expect(vol):
    """What CdInit / CdReset(0|1) must show: Getstat, Init, Demute sent, three first responses and Init's second (Q4); the volume stores
    for those that make them (Q10)."""
    return dict(commands=[GETSTAT, INIT, DEMUTE], ints=3, int2=1, **(dict(vol=VOL_STORES) if vol else {}))


def W(cycles):
    """Loop iterations of the stub's spin (about 8 CPU cycles each, measured) that last about `cycles`."""
    return max(1, cycles // 8)


def init_steps():
    return [call("init", "ResetGraph(0)", "ResetGraph", 0, delay=W(200000)),
            call("init", "CdSyncCallback", "CdSyncCallback", "cb_sync_entry"),
            call("init", "CdReadyCallback", "CdReadyCallback", "cb_ready_entry"),
            call("init", "CdInit", "CdInit", delay=W(8_000_000), expect=reset_expect(True)),
            call("init", "CdSyncCallback-again", "CdSyncCallback", "cb_sync_entry"),
            call("init", "CdReadyCallback-again", "CdReadyCallback", "cb_ready_entry")]


def settle(case, tag, cycles=400_000):
    """CdSync(0): wait for the command in flight (the library blocks), then idle `cycles`."""
    return sync(case, tag, 0, delay=W(cycles))


def seek(case, tag, lba, **kw):
    return ctl(case, tag, SEEKP, msf(lba), **kw)


def mode(case, value, tag=None, **kw):
    return ctl(case, tag or f"Setmode-{value:02x}", SETMODE, [value], delay=W(20_000), **kw)


def case_fresh():
    """A drive nothing has positioned: the first case after the init steps (`--only fresh` is the same; later cases have moved the head, and
    CdInit keeps it, Q4). GetlocP before any position, then a ReadS with no Setloc and no SeekP (what does it read, from where, and does the
    head then have a position?), GetlocP while reading, after a Pause, and the delivered sector located in the image."""
    s, c = [], "fresh"
    take = dict(take=(RING, 3, True, 512, RING + 0x4000), window=(0, 223000), hdr=True)
    s.append(ctl(c, "GetlocP-fresh", GETLOCP, delay=W(100_000)))
    s.append(mode(c, 0xA0))
    s.append(call(c, "take-on", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x4000)], **take))
    # the sectors Redux delivers here are all zero (their place in the image is `ambiguous`, stated: `ident`): no `located`, the position is GetlocP's
    # Q8's facts: the INT3, the INT1 with its sector (header read; zeros, so `ambiguous` is the identification), and 60 ticks later the INT5 with the
    # ready callback called with interrupt 5 (what Redux does: the plan needs both to be seen, not their times or bytes)
    s.append(ctl(c, "ReadS-no-Setloc", READS, delay=W(3_000_000),
                 expect=dict(ints=2, int5=1, ready5=1, int1=1, cbready=2, takes=2, hdrs=2, ident=1)))
    s.append(ctl(c, "GetlocP-reading", GETLOCP, delay=W(100_000)))
    s.append(ctl(c, "Pause", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause"))
    s.append(ctl(c, "GetlocP-after-read", GETLOCP, delay=W(100_000)))
    return s


def case_ack():
    """First response of every command, three samples each with different idle times before the call."""
    s, c = [], "ack"
    for k, extra in enumerate((0, 1234, 40_001)):
        d = W(300_000 + extra)
        cb = dict(expect=dict(cbsync=1))        # the sync callback runs inside the call (Q1)
        s.append(ctl(c, f"Getstat-{k}", GETSTAT, delay=d, **cb))
        s.append(ctl(c, f"Setmode-{k}", SETMODE, [0xA0], delay=d, **cb))
        s.append(ctl(c, f"Setfilter-{k}", SETFILTER, [1, 0], delay=d, **cb))
        s.append(ctl(c, f"Setloc-{k}", SETLOC, msf(172), delay=d, **cb))
        s.append(ctl(c, f"GetlocP-{k}", GETLOCP, delay=d, **cb))
        s.append(ctl(c, f"Pause-idle-{k}", PAUSE, delay=d, **cb))
        s.append(seek(c, f"SeekP-{k}", 172, delay=W(20_000)))
        s.append(settle(c, f"wait-SeekP-{k}", 300_000 + extra))
    cb_ = dict(cbsync=1)      # Q1/Q6: every command's sync callback, the reads' at their INT3 and the Pause's at its INT2
    s.append(ctl(c, "ReadN", READN, delay=W(1_000_000), expect=dict(cb_, **sector_due(0xA0, 1_000_000))))        # Pause below is "Pause while reading"
    s.append(ctl(c, "Pause-reading", PAUSE, delay=W(1_000_000), expect=cb_))
    s.append(ctl(c, "ReadS", READS, delay=W(1_000_000), expect=dict(cb_, **sector_due(0xA0, 1_000_000))))
    s.append(ctl(c, "Pause-reading2", PAUSE, delay=W(1_000_000), expect=cb_))
    s.append(ctl(c, "Init", INIT, delay=W(100_000)))
    s.append(settle(c, "wait-Init", 300_000))
    s.append(ctl(c, "Init-again", INIT, delay=W(100_000)))
    s.append(settle(c, "wait-Init-again", 300_000))
    return s


def case_seek():
    """SeekP's INT2 against the distance, forward and backward, and against the state (idle, after a read)."""
    s, c = [], "seek"
    base = 1000
    s.append(seek(c, "to-base", base, delay=W(20_000)))
    s.append(settle(c, "wait-base"))
    pos = base
    for d in (0, 1, 2, 5, 10, 30, 100, 300, 1000, 3000, 10000, 30000, 100000, 200000):
        for sign in (1, -1):
            tgt = pos + sign * d if d else pos
            if tgt < 0 or tgt > 222000:
                continue
            s.append(seek(c, f"{pos}-to-{tgt}", tgt, delay=W(20_000)))
            s.append(settle(c, f"wait-{pos}-to-{tgt}"))
            pos = tgt
            if d == 0:
                break
    return s


def case_seekthr():
    """The distance at which SeekP's INT2 stops being immediate: forward and backward from a base."""
    s, c = [], "seekthr"
    base = 20000
    for d in (10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 22, 24, 26, 28, 30):
        for sign in (1, -1):
            s.append(seek(c, f"base-{d}{'+' if sign > 0 else '-'}", base, delay=W(20_000)))
            s.append(settle(c, f"wait-base-{d}{'+' if sign > 0 else '-'}"))
            s.append(seek(c, f"{d}{'+' if sign > 0 else '-'}", base + sign * d, delay=W(20_000)))
            s.append(settle(c, f"wait-{d}{'+' if sign > 0 else '-'}"))
    return s


def case_read():
    """The implicit seek and the first sector's delay of a read against the distance (2x, then 1x)."""
    s, c = [], "read"
    for md in (0xA0, 0x20):
        s.append(mode(c, md))
        base = 110000
        s.append(seek(c, f"to-base-{md:02x}", base, delay=W(20_000)))
        s.append(settle(c, f"wait-base-{md:02x}"))
        for d in (0, 1, 2, 10, 100, 1000, 10000, 100000):
            for sign in (1, -1):
                s.append(ctl(c, f"Setloc-{md:02x}-{sign * d:+d}", SETLOC, msf(base + sign * d), delay=W(20_000)))
                s.append(ctl(c, f"ReadS-{md:02x}-{sign * d:+d}", READS, delay=W(1_300_000 if md == 0xA0 else 2_300_000)))
                s.append(ctl(c, f"Pause-{md:02x}-{sign * d:+d}", PAUSE, delay=W(20_000)))
                s.append(settle(c, f"wait-Pause-{md:02x}-{sign * d:+d}"))
                s.append(seek(c, f"back-{md:02x}-{sign * d:+d}", base, delay=W(20_000)))
                s.append(settle(c, f"wait-back-{md:02x}-{sign * d:+d}"))
                if d == 0:
                    break
    return s


def case_readpos():
    """CdControl/CdControlB(ReadN|ReadS, pos) with a position and no Setloc of ours: which commands reach the controller (a Setloc first?), the
    responses and callbacks, the sector the read delivers first, and the time to the first response of the read against SeekP's
    (`case_seek`'s pair). Both modes; a position at the head and far away; a bad position; a position given to a read already running;
    the blocking call."""
    s, c = [], "readpos"
    take = dict(take=(RING, 3, True, 512), window=(0, 223000), hdr=True)
    s.append(mode(c, 0xA0))
    s.append(call(c, "take-on", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x10000)], **take))
    for name, cmd in (("ReadN", READN), ("ReadS", READS)):
        for lba in (172, 5000, 60000):
            s.append(ctl(c, f"{name}-pos-{lba}", cmd, msf(lba), delay=W(900_000), expect=dict(TAKEN)))
            s.append(ctl(c, f"Pause-{name}-{lba}", PAUSE, delay=W(20_000)))
            s.append(settle(c, f"wait-Pause-{name}-{lba}", 300_000))
            s.append(ctl(c, f"GetlocP-{name}-{lba}", GETLOCP, delay=W(20_000)))
        # a position given while a read is running
        s.append(ctl(c, f"{name}-pos-first", cmd, msf(60000), delay=W(900_000), expect=dict(TAKEN)))
        s.append(ctl(c, f"{name}-pos-during", cmd, msf(172), delay=W(900_000), expect=dict(TAKEN)))
        s.append(ctl(c, f"Pause-{name}-during", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-Pause-{name}-during", 300_000))
        # a bad position (Q7: Redux answers a bad Setloc with INT3): does the read start, and from where?
        s.append(ctl(c, f"{name}-pos-bad", cmd, [0x00, 0x60, 0x00], delay=W(1_300_000), expect=dict(TAKEN)))   # the read goes on: sectors, located, headers
        s.append(ctl(c, f"GetlocP-{name}-bad", GETLOCP, delay=W(20_000)))
        s.append(ctl(c, f"Pause-{name}-bad", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-Pause-{name}-bad", 300_000))
    # the blocking call
    s.append(ctl(c, "CdControlB-ReadN-pos", READN, msf(5000), fn="CdControlB", delay=W(900_000), expect=dict(TAKEN)))
    s.append(ctl(c, "Pause-B", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause-B", 300_000))
    # 1x
    s.append(mode(c, 0x20))
    s.append(ctl(c, "ReadN-pos-1x", READN, msf(5000), delay=W(2_300_000), expect=dict(TAKEN)))
    s.append(ctl(c, "Pause-1x", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause-1x", 300_000))
    s.append(mode(c, 0xA0, "Setmode-a0-end"))
    return s


def case_pause():
    """Pause's INT2 in each state."""
    s, c = [], "pause"
    for md in (0xA0, 0x20):
        s.append(mode(c, md))
        s.append(seek(c, f"to-172-{md:02x}", 172, delay=W(20_000)))
        s.append(settle(c, f"wait-172-{md:02x}"))
        for k, run in enumerate((300_000, 700_000, 1_700_000)):
            s.append(ctl(c, f"ReadS-{md:02x}-{k}", READS, delay=W(run), expect=sector_due(md, run)))     # a read that had time to deliver shows it
            s.append(ctl(c, f"Pause-reading-{md:02x}-{k}", PAUSE, delay=W(20_000)))
            s.append(settle(c, f"wait-Pause-{md:02x}-{k}"))
            s.append(ctl(c, f"Pause-paused-{md:02x}-{k}", PAUSE, delay=W(20_000)))
            s.append(settle(c, f"wait-Pause2-{md:02x}-{k}"))
    return s


def case_stall():
    """Several INT1 in a row after each way of starting a read (long windows, both speeds): the gaps between them show any pause in
    the stream."""
    s, c = [], "stall"
    L = 172
    for md in (0xA0, 0x20):
        long = W(45 * 225_792 * (1 if md & 0x80 else 2))
        lg = dict(expect=dict(int1=3, cbready=3))       # three INT1: the first, the one after the stall and one more (the periods are measured)
        t = f"{md:02x}"
        s.append(mode(c, md))
        s.append(seek(c, f"SeekP-L-{t}", L, delay=W(20_000)))
        s.append(settle(c, f"wait-1-{t}"))
        s.append(ctl(c, f"ReadS-after-SeekP-{t}", READS, delay=long, **lg))
        s.append(ctl(c, f"Pause-1-{t}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-2-{t}"))
        s.append(ctl(c, f"Setloc-L-{t}", SETLOC, msf(L), delay=W(20_000)))
        s.append(ctl(c, f"ReadS-Setloc-from-paused-{t}", READS, delay=long, **lg))
        s.append(ctl(c, f"Pause-2-{t}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-3-{t}"))
        s.append(ctl(c, f"ReadS-resume-{t}", READS, delay=long, **lg))
        s.append(ctl(c, f"Pause-3-{t}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-4-{t}"))
        s.append(seek(c, f"SeekP-L2-{t}", 60000, delay=W(20_000)))
        s.append(settle(c, f"wait-5-{t}"))
        s.append(ctl(c, f"Setloc-head-{t}", SETLOC, msf(60000), delay=W(20_000)))
        s.append(ctl(c, f"ReadS-Setloc-head-{t}", READS, delay=long, **lg))
        s.append(ctl(c, f"Pause-4-{t}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-6-{t}"))
        s.append(ctl(c, f"Setloc-far-{t}", SETLOC, msf(150000), delay=W(20_000)))
        s.append(ctl(c, f"ReadS-far-{t}", READS, delay=W(2_000_000)))
        s.append(ctl(c, f"ReadS-restart-{t}", READS, delay=long, **lg))
        s.append(ctl(c, f"Pause-5-{t}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-7-{t}"))
    return s


# a read that is given time for its first sector with the take on: INT1, the ready callback, the sector located in the image
# (its LBA is what the "which sector comes next" facts rest on) and its header read
TAKEN = dict(int1=1, cbready=1, takes=1, located=1, hdrs=1)


def case_resume():
    """The readings of the read rules: Pause then ReadS (is the last sector repeated?), ReadS during a read, ReadS after SeekP with no
    Setloc, a Setloc to the very next sector, a Pause just after a read to a far target."""
    s, c = [], "resume"
    take = dict(take=(RING, 3, True, 512), window=(0, 223000), hdr=True)
    s.append(mode(c, 0xA0))
    s.append(call(c, "take-on", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x10000)], **take))
    s.append(seek(c, "to-172", 172, delay=W(20_000)))
    s.append(settle(c, "wait-172"))
    s.append(ctl(c, "Setloc-172", SETLOC, msf(172), delay=W(20_000)))
    s.append(ctl(c, "ReadS-1", READS, delay=W(900_000), expect=dict(TAKEN)))
    s.append(ctl(c, "Pause-1", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause-1", 300_000))
    s.append(ctl(c, "GetlocP-paused", GETLOCP, delay=W(20_000)))
    s.append(ctl(c, "ReadS-resume", READS, delay=W(900_000), expect=dict(TAKEN)))
    s.append(ctl(c, "ReadS-during", READS, delay=W(900_000), expect=dict(TAKEN)))
    s.append(ctl(c, "ReadN-during", READN, delay=W(900_000), expect=dict(TAKEN)))
    s.append(ctl(c, "Pause-2", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause-2", 300_000))
    s.append(ctl(c, "Setloc-172b", SETLOC, msf(172), delay=W(20_000)))
    s.append(seek(c, "SeekP-172b", 172, delay=W(20_000)))
    s.append(settle(c, "wait-SeekP-172b", 300_000))
    s.append(ctl(c, "ReadS-after-SeekP", READS, delay=W(900_000), expect=dict(TAKEN)))
    s.append(ctl(c, "Pause-3", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause-3", 300_000))
    s.append(ctl(c, "GetlocP-after", GETLOCP, delay=W(20_000)))
    s.append(ctl(c, "Setloc-next", SETLOC, msf(173), delay=W(20_000)))
    s.append(ctl(c, "ReadS-next", READS, delay=W(900_000), expect=dict(TAKEN)))
    s.append(ctl(c, "Pause-4", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause-4", 300_000))
    s.append(ctl(c, "Setloc-far", SETLOC, msf(150000), delay=W(20_000)))
    s.append(ctl(c, "ReadS-far", READS, delay=W(20_000)))
    s.append(ctl(c, "Pause-in-seek", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-Pause-in-seek", 3_000_000))
    s.append(ctl(c, "GetlocP-cancelled", GETLOCP, delay=W(20_000)))
    s.append(ctl(c, "Getstat-cancelled", GETSTAT, delay=W(2_000_000)))
    return s


def case_setloc():
    s, c = [], "setloc"
    for k, p in enumerate(([0x00, 0x02, 0x22], [0x00, 0x02, 0x1A], [0x0A, 0x02, 0x22], [0x00, 0x60, 0x00], [0x00, 0x59, 0x75],
                           [0x00, 0x00, 0x00], [0x99, 0x59, 0x74], [0x74, 0x00, 0x00], [0x00, 0x02], [0xA0, 0x02, 0x22])):
        s.append(ctl(c, f"Setloc-{k}-{bytes(p).hex()}", SETLOC, p, delay=W(300_000)))
    s.append(ctl(c, "SeekP-bad", SEEKP, [0x00, 0x60, 0x00], delay=W(300_000)))
    s.append(ctl(c, "ReadS-after-bad", READS, delay=W(500_000)))
    s.append(ctl(c, "Pause", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait", 300_000))
    return s


def case_getlocp():
    s, c = [], "getlocp"
    s.append(ctl(c, "GetlocP-after-init", GETLOCP, delay=W(100_000)))
    s.append(seek(c, "SeekP-5000", 5000, delay=W(20_000)))
    s.append(settle(c, "wait-seek"))
    s.append(ctl(c, "GetlocP-after-seek", GETLOCP, delay=W(100_000)))
    s.append(mode(c, 0xA0))
    s.append(ctl(c, "Setloc-60000", SETLOC, msf(60000), delay=W(20_000)))
    s.append(ctl(c, "ReadS", READS, delay=W(1_000_000), expect=sector_due(0xA0, 1_000_000)))        # "while reading": a sector arrived
    s.append(ctl(c, "GetlocP-reading", GETLOCP, delay=W(200_000)))
    s.append(ctl(c, "GetlocP-reading2", GETLOCP, delay=W(200_000)))
    s.append(ctl(c, "Pause", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-pause"))
    s.append(ctl(c, "GetlocP-paused", GETLOCP, delay=W(100_000)))
    s.append(ctl(c, "Setloc-70000", SETLOC, msf(70000), delay=W(20_000)))
    s.append(ctl(c, "GetlocP-after-Setloc", GETLOCP, delay=W(100_000)))
    return s


def case_lib():
    """What the library returns and when its callbacks run (CdControl in flight, CdSync, CdControlB)."""
    s, c = [], "lib"
    s.append(sync(c, "CdSync1-idle", 1, delay=W(1000)))
    s.append(sync(c, "CdSync0-idle", 0, delay=W(1000)))
    s.append(ctl(c, "CdControlB-Getstat", GETSTAT, fn="CdControlB", delay=W(20_000), expect=dict(cbsync=1)))
    s.append(seek(c, "SeekP-far", 150000, delay=W(100_000)))
    s.append(sync(c, "CdSync1-busy", 1, delay=W(1000)))
    s.append(ctl(c, "Getstat-busy", GETSTAT, delay=W(1000), expect=dict(int2=1, cbsync=2)))   # waits for the SeekP in flight (its INT2 and callback), then its own
    s.append(sync(c, "CdSync1-after", 1, delay=W(1000)))
    s.append(seek(c, "SeekP-near", 1000, delay=W(100_000)))
    s.append(sync(c, "CdSync0-busy", 0, delay=W(1000), expect=dict(int2=1, cbsync=1)))
    s.append(sync(c, "CdSync1-after0", 1, delay=W(1000)))
    s.append(ctl(c, "CdControlB-SeekP", SEEKP, msf(150000), fn="CdControlB", delay=W(100_000), expect=dict(int2=1, cbsync=1)))   # blocks until its last response
    s.append(sync(c, "CdSync1-after-B", 1, delay=W(1000)))
    s.append(settle(c, "wait"))
    s.append(ctl(c, "CdControlB-Pause", PAUSE, fn="CdControlB", delay=W(100_000), expect=dict(cbsync=1)))
    s.append(sync(c, "CdSync1-after-BP", 1, delay=W(1000)))
    s.append(settle(c, "wait2"))
    s.append(ctl(c, "CdControlB-Getstat2", GETSTAT, fn="CdControlB", delay=W(20_000), expect=dict(cbsync=1)))
    s.append(call(c, "CdStatus", "CdStatus", delay=W(1000)))
    s.append(call(c, "CdLastCom", "CdLastCom", delay=W(1000)))
    s.append(call(c, "CdMode", "CdMode", delay=W(1000)))
    s.append(call(c, "CdLastPos", "CdLastPos", delay=W(1000)))
    return s


def case_reset():
    s, c = [], "reset"
    s.append(call(c, "CdReset-0", "CdReset", 0, delay=W(8_000_000), expect=reset_expect(False)))
    s.append(call(c, "CdSyncCallback", "CdSyncCallback", "cb_sync_entry"))
    s.append(call(c, "CdReadyCallback", "CdReadyCallback", "cb_ready_entry"))
    s.append(ctl(c, "GetlocP-after-reset0", GETLOCP, delay=W(100_000)))
    s.append(call(c, "CdReset-1", "CdReset", 1, delay=W(8_000_000), expect=reset_expect(True)))
    s.append(ctl(c, "Getstat-after-reset1", GETSTAT, delay=W(100_000)))
    s.append(call(c, "CdInit-again", "CdInit", delay=W(8_000_000), expect=reset_expect(True)))
    return s


def case_resetstate():
    """What CdInit, CdReset(0) and CdReset(1) leave of the drive's state: the head's position (GetlocP after a seek), a pending Setloc
    (a read with no Setloc of its own, its first sector's header read through a take), the Setmode value (a read at 2x before, whether its sectors
    still come one period apart, 60 ticks, or two, 120)."""
    s, c = [], "resetstate"
    take = dict(take=(RING, 3, True, 512, RING + 0x4000), window=(0, 223000), hdr=True)
    s.append(call(c, "take-on", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x4000)], **take))
    for name, fn, arg in (("CdReset0", "CdReset", 0), ("CdReset1", "CdReset", 1), ("CdInit", "CdInit", None)):
        args = () if arg is None else (arg,)
        s.append(mode(c, 0xA0, tag=f"Setmode-a0-{name}"))
        s.append(seek(c, f"SeekP-5000-{name}", 5000, delay=W(20_000)))
        s.append(settle(c, f"wait-{name}"))
        s.append(ctl(c, f"Setloc-70000-{name}", SETLOC, msf(70000), delay=W(20_000)))
        s.append(call(c, f"{name}", fn, *args, delay=W(8_000_000), expect=reset_expect(name != "CdReset0")))
        s.append(call(c, f"CdSyncCallback-{name}", "CdSyncCallback", "cb_sync_entry"))
        s.append(call(c, f"CdReadyCallback-{name}", "CdReadyCallback", "cb_ready_entry"))
        s.append(ctl(c, f"GetlocP-after-{name}", GETLOCP, delay=W(100_000)))
        s.append(ctl(c, f"ReadS-no-Setloc-{name}", READS, delay=W(3_000_000), expect=dict(TAKEN)))
        s.append(ctl(c, f"Pause-{name}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-Pause-{name}"))
    return s


def case_mix():
    s, c = [], "mix"
    s.append(call(c, "CdMix-11-22-33-44", "CdMix", PARAM, pre=[(PARAM, bytes([0x11, 0x22, 0x33, 0x44]))], delay=W(20_000), expect=dict(vol=VOL_STORES)))
    s.append(call(c, "CdMix-80-00-80-00", "CdMix", PARAM, pre=[(PARAM, bytes([0x80, 0x00, 0x80, 0x00]))], delay=W(20_000), expect=dict(vol=VOL_STORES)))
    s.append(call(c, "CdMix-FF-FF-FF-FF", "CdMix", PARAM, pre=[(PARAM, bytes([0xFF, 0xFF, 0xFF, 0xFF]))], delay=W(20_000), expect=dict(vol=VOL_STORES)))
    return s


XA_LBA = 52979          # XA1812E.XA: 20 audio+real-time sectors (channels 0..19), 12 data sectors, 20 audio, 12 data...


def case_xa():
    """Setmode with and without XA-ADPCM (bit 6) and the filter (bit 3) on XA1812E.XA: which sectors raise INT1 and when (each delivered
    sector's header is read from the buffer through CdGetSector: the whole sector with Setmode bit 5, else its 2048 data bytes)."""
    s, c = [], "xa"
    modes = ((0xE8, [1, 0]), (0xE8, [1, 5]), (0xE8, [2, 0]), (0xE0, None), (0xA8, [1, 0]), (0xA0, None), (0x68, [1, 0]), (0x28, [1, 0]),
             (0xC8, [1, 0]), (0x88, [1, 0]), (0x80, None), (0x48, None))
    for md, filt in modes:
        tag = f"{md:02x}" + ("" if filt is None else f"-f{filt[0]}c{filt[1]}")
        s.append(ctl(c, f"Setmode-{tag}", SETMODE, [md], delay=W(20_000)))
        if filt is not None:
            s.append(ctl(c, f"Setfilter-{tag}", SETFILTER, filt, delay=W(20_000)))
        take = dict(take=(RING, 3, True, 512), hdr=True) if md & 0x20 else dict(take=(RING, 512, True), hdr=False)
        s.append(call(c, f"take-on-{tag}", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x10000)], window=(XA_LBA, XA_LBA + 700), **take))
        s.append(ctl(c, f"Setloc-{tag}", SETLOC, msf(XA_LBA), delay=W(20_000)))
        # with XA-ADPCM on, the sectors of the playing file are decoded, not delivered: INT1 and the ready callback may legitimately
        # not come at all (that is what this case measures), so only the command's own response is required
        # a mode that delivers sectors (bit 6 clear, or the data sectors at 2x) must show INT1, the ready callback and the take; at 1x with
        # bit 6 the window ends inside the reposition stall, so nothing is required there beyond the command's own response
        delivers = not md & 0x40 or md & 0x80
        # which kind of sector raised each INT1 is what Q9 is about: a whole-sector take (bit 5) has its header read (`hdrs`) and its place in
        # the image found (`located`); a payload-only take is placed by its bytes (`ident`: located, or stated `ambiguous`, never `none`), and
        # with bit 6 clear (0x80, 0x88) at least one (the data sectors) must be located; with bit 6 set (0xC8) the delivered data sectors are
        # all `ambiguous` in Redux, which is accepted explicitly
        ident = dict(int1=1, cbready=1, takes=1, ident=1)
        if md & 0x20:
            ident.update(hdrs=1, located=1)
        elif not md & 0x40:
            ident.update(located=1)
        s.append(ctl(c, f"ReadS-{tag}", READS, delay=W((70 if md & 0x80 else 35) * 451_584 // (2 if md & 0x80 else 1)),
                     expect=ident if delivers else dict(int1=0, cbready=0)))
        s.append(ctl(c, f"Pause-{tag}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-{tag}", 300_000))
    return s


def case_cbctl():
    """The library called from inside its own callbacks, the way the game's ready callbacks issue Pause (Cd_ready_cb_buffer, Cd_ready_cb_ring
    in src/main/cd_loader.c: CdSync(1) until it says something, then CdControl(Pause)): the ready callback takes the 3-word header and
    the 0x200 data words of the sector it is told about, then (skip = how many callbacks pass first) makes the call; the sync callback makes
    its own. Each step is judged by what the log shows: the return value and cycle count of the call inside the callback, when the
    command's INT3 and INT2 and the sync callback arrive relative to the callback's end, and whether later INT1 still come."""
    s, c = [], "cbctl"
    take = dict(take=(RING, 3, True, 512, RING + 0x4000), window=(172, 400), hdr=True)
    CC = dict(param=PARAM2, result=RES2)
    s.append(mode(c, 0xA0))
    s.append(call(c, "take-on", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x4000)], **take))
    s.append(seek(c, "to-172", 172, delay=W(20_000)))
    s.append(settle(c, "wait-172", 300_000))
    for n, (fn, skip, presync) in enumerate((("CdControl", 2, True), ("CdControl", 0, True), ("CdControlB", 2, True), ("CdControl", 2, False),
                                              ("CdControlB", 0, False))):
        t = f"{fn}-skip{skip}{'-sync' if presync else ''}"
        s.append(ctl(c, f"Setloc-{t}", SETLOC, msf(172), delay=W(20_000)))
        s.append(ctl(c, f"ReadS-Pause-in-ready-{t}", READS, delay=W(8_500_000 if skip else 2_500_000), fill=[(RES2, 16)],
                     look=[("cbresult", RES2, 8)], cbctl=dict(mask=1, fn=fn, cmd=PAUSE, skip=skip, presync=presync, **CC),
                     expect=dict(cc_calls=1, cbready=skip + 1, takes=skip + 1, int2=1, cbsync=2, **(dict(cc_sync=1) if presync else {}))))     # the ReadS's own sync callback and the Pause's
        s.append(settle(c, f"wait-{t}", 300_000))
        s.append(ctl(c, f"Getstat-after-{t}", GETSTAT, delay=W(1_300_000)))
        s.append(ctl(c, f"ReadS-resume-{t}", READS, delay=W(1_500_000), expect=dict(TAKEN)))
        s.append(ctl(c, f"Pause-{t}", PAUSE, delay=W(20_000)))
        s.append(settle(c, f"wait-resume-{t}", 300_000))
    # the sync callback: a command from inside the callback of another command, the callback of a command with two responses
    for fn in ("CdControl", "CdControlB"):
        for cmd, nm in ((GETSTAT, "Getstat"), (PAUSE, "Pause")):
            t = f"{fn}-{nm}"
            s.append(seek(c, f"SeekP-far-{t}", 150000 if cmd == GETSTAT else 1000, delay=W(2_500_000), fill=[(RES2, 16)], look=[("cbresult", RES2, 8)],
                          cbctl=dict(mask=2, fn=fn, cmd=cmd, presync=True, **CC), expect=dict(cc_calls=1, cbsync=2, int2=1, cc_sync=1)))     # the outer SeekP's callback and the commanded one's
            s.append(settle(c, f"wait-sync-{t}", 300_000))
    # a callback issuing a command while another is still in flight (the ready callback of a read, Setloc then SeekP from the foreground)
    s.append(ctl(c, "Setloc-inflight", SETLOC, msf(172), delay=W(20_000)))
    s.append(ctl(c, "ReadS-GetlocP-in-ready", READS, delay=W(8_500_000), fill=[(RES2, 16)], look=[("cbresult", RES2, 8)],
                 cbctl=dict(mask=1, fn="CdControl", cmd=GETLOCP, skip=1, presync=True, **CC), expect=dict(cc_calls=1, cbready=2, takes=2, cbsync=2, cc_sync=1)))      # the ReadS's own sync callback and the GetlocP's
    s.append(ctl(c, "Pause-end", PAUSE, delay=W(20_000)))
    s.append(settle(c, "wait-end", 300_000))
    return s


def case_resbuf():
    """Which responses of a command the library writes through the `result` pointer given to CdControl: a buffer filled with a marker, the
    call, a step that ends before the command's second response (INT2) is due (the buffer is read: the first response's bytes?), then
    the buffer is overwritten with a second marker from the probe and a step that outlasts the INT2 reads it again (did the INT2's
    bytes go through the pointer, or to the buffer the library hands the sync callback?). Pause of a read (its INT3 and INT2 both stat
    bytes) and SeekP (a far one)."""
    s, c = [], "resbuf"
    take = dict(take=(RING, 3, True, 512, RING + 0x4000), window=(172, 400), hdr=True)
    marker = bytes([0xEE] * 16)
    s.append(mode(c, 0xA0))
    s.append(call(c, "take-on", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x4000)], **take))
    s.append(seek(c, "to-172", 172, delay=W(20_000)))
    s.append(settle(c, "wait-172", 300_000))
    s.append(ctl(c, "Setloc-172", SETLOC, msf(172), delay=W(20_000)))
    s.append(ctl(c, "ReadS", READS, delay=W(1_500_000), expect=dict(int1=1, cbready=1)))
    # Pause: the first response (INT3) is in when the call returns; the INT2 is due about 7000 cycles later
    s.append(ctl(c, "Pause-first", PAUSE, delay=W(100)))
    s.append(call(c, "Pause-after-second", "CdLastCom", pre=[(RES, marker)], look=[("result", RES, 8)], delay=W(100_000),
                  expect=dict(int2=1, cbsync=1)))
    # SeekP far: INT3 at once, INT2 about 1.8 million cycles later
    s.append(seek(c, "SeekP-first", 150000, delay=W(100)))
    s.append(call(c, "SeekP-after-second", "CdLastCom", pre=[(RES, marker)], look=[("result", RES, 8)], delay=W(2_500_000),
                  expect=dict(int2=1, cbsync=1)))
    return s


def case_ctrl():
    """The controls (they run after every other case and with every --only; they install the callbacks they need themselves): the
    instrumentation sees what the CPU does at the controller's ports (`ctl_ports`: 4 index stores, 5 status reads, 3 loads of the response
    FIFO 0x1F801801, 4 loads of 0x1F801803), a SeekP gives its two interrupts (INT2 included, with the response bytes read) and its sync
    callback entered and left, a read with a take gives INT1, a ready callback and a take, and a Pause gives its INT2 and sync callback.
    If one of these does not show, the probe measured nothing and the run fails."""
    s, c = [], "ctrl"
    # the callbacks it needs are its own to install: another case (reset) leaves the library with none
    s.append(call(c, "CdSyncCallback", "CdSyncCallback", "cb_sync_entry"))
    s.append(call(c, "CdReadyCallback", "CdReadyCallback", "cb_ready_entry"))
    s.append(call(c, "ctl_ports", "ctl_ports", delay=W(20_000),
                  expect=dict(ports=dict(status_reads=5, index_stores=[1, 0, 1, 0], loads1=3, loads3=4))))
    s.append(seek(c, "SeekP-control", 150000, delay=W(2_500_000), expect=dict(cbsync=1, int2=1)))
    s.append(settle(c, "wait-control", 300_000))
    s.append(mode(c, 0xA0))
    s.append(call(c, "take-on-control", "CdReadyCallback", "cb_ready_entry", fill=[(RING, 0x4000)],
                  take=(RING, 3, True, 512, RING + 0x4000), window=(172, 400), hdr=True))
    s.append(ctl(c, "Setloc-control", SETLOC, msf(172), delay=W(20_000)))
    s.append(ctl(c, "ReadS-control", READS, delay=W(2_500_000), expect=dict(int1=1, cbready=1, takes=1)))
    s.append(ctl(c, "Pause-control", PAUSE, delay=W(20_000), expect=dict(int2=1, cbsync=1)))
    s.append(settle(c, "wait-control-2", 300_000))
    return s


CASES = dict(fresh=case_fresh, ack=case_ack, seek=case_seek, seekthr=case_seekthr, read=case_read, pause=case_pause, resume=case_resume, stall=case_stall, setloc=case_setloc, readpos=case_readpos,
             getlocp=case_getlocp, lib=case_lib, reset=case_reset, resetstate=case_resetstate, mix=case_mix, xa=case_xa, cbctl=case_cbctl, resbuf=case_resbuf)
ALWAYS = ("init", "ctrl")        # the cases every run has (--only keeps them)


def make_steps():
    """Every case after the common init (the init steps are `init_steps()`; --only keeps them, so a case is selected by name)."""
    s = init_steps()
    for fn in CASES.values():
        s.extend(fn())
    s.extend(case_ctrl())
    return mark_pairs(s)


def mark_pairs(plan):
    """A SeekP or Init (CdControl/CdControlB) followed by the `CdSync(0)` that waits for it is one measurement: its second response (INT2)
    may come in either step (near seeks answer at once, far ones and Init later), and each must show it with its response bytes
    (`validate`: `pair`). Marks the steps in place."""
    for a, b in zip(plan, plan[1:]):
        if (a["fn"] in ("CdControl", "CdControlB") and a["args"] and a["args"][0] in (SEEKP, INIT) and b["case"] == a["case"]
                and b["fn"] == "CdSync" and b["args"] and b["args"][0] == 0):
            key = f"{a['case']}/{a['tag']}"
            a["expect"] = dict(a.get("expect") or {}, pair=key, pair_int2=1)
            b["expect"] = dict(b.get("expect") or {}, pair=key)
            # Q1/Q6: the sync callback at the command's last response, in either step; required for every Init and for the SeekP of `ack`
            # (the case that measures the callbacks of the commands; Q3's facts are INT times)
            if a["args"][0] == INIT or a["case"] == "ack":
                a["expect"]["pair_cbsync"] = 1
    return plan


# --- output --------------------------------------------------------------------------------------------------------

def commands(step):
    """[(t, command byte, [parameter bytes])]: the command bytes the library wrote to the controller (port 1, register index 0)
    with the parameter bytes (port 2, index 0) written since the previous command."""
    out, params = [], []
    for kind, t, p in sorted((e for e in step.events if e[0] == "pw"), key=lambda e: e[1]):
        off, idx, val, _ = p
        if idx != 0 or val is None:
            continue
        if off == 2:
            params.append(val)
        elif off == 1:
            out.append((t, val, params))
            params = []
    return out


def interrupts(step):
    """[(t, interrupt number, [response bytes])]: what the library's handler saw, one entry per interrupt: t is the first read of the
    interrupt flag register (port 3, index 1) with a nonzero number, the bytes are the response FIFO reads (port 1, index 1) up to the
    acknowledging write to port 3 (index 1)."""
    out, cur = [], None
    for kind, t, p in sorted((e for e in step.events if e[0] in ("pw", "pr")), key=lambda e: e[1]):
        off, idx, val, _ = p
        if kind == "pr" and off == 3 and idx == 1 and val is not None and val & 7 and cur is None:
            cur = [t, val & 7, []]
        elif kind == "pr" and off == 1 and idx == 1 and cur is not None:
            cur[2].append(val)
        elif kind == "pw" and off == 3 and idx == 1 and cur is not None:
            out.append((cur[0], cur[1], cur[2]))
            cur = None
    return out


def callbacks(step):
    """[(t, 'sync'|'ready', interrupt number passed, result bytes)]."""
    return [(t, k[2:], p[0], p[1]) for k, t, p in step.events if k in ("cbsync", "cbready")]


def volume_writes(step):
    """[(t, port, index, value)]: the stores to the volume registers (ports 2 and 3 with register index 2, ports 1, 2 and 3 with index 3)."""
    return [(t, 0x1800 + p[0], p[1], p[2]) for k, t, p in step.events
            if k == "pw" and ((p[0] in (2, 3) and p[1] == 2) or (p[0] in (1, 2, 3) and p[1] == 3))]


def callback_calls(step):
    """[(t, kind, dict(text=...))]: the library calls the stub's callbacks made (a step's `cbctl`) and every callback's end, in time
    order, each as one short phrase: `call cmd 09 (CdControl)` / `CdSync(1)=2` / `returned 1 in 1.4t` / `cb ends`."""
    out = []
    names = {}
    for kind, t, p in step.events:
        if kind == "ccall":
            names[t] = p
            out.append((t, p["kind"], dict(text=f"call cmd {p['cmd']:02x} fn {p['fn']:08x}")))
        elif kind == "ccsync":
            out.append((t, "?", dict(text=f"CdSync(1) = {p}")))
        elif kind == "cret":
            out.append((t, "?", dict(text=f"returned {p['value']:#x} after {p['cycles'] / TICK:.2f}t")))
        elif kind == "cbend" and (any(k == "ccall" for k, _, _ in step.events)):
            out.append((t, p, dict(text="cb ends")))
    for i, (t, k, d) in enumerate(out):
        if k == "?":    # a CdSync / return inside a callback: the kind of the call before it
            prev = [x for x in out[:i] if x[1] != "?"]
            out[i] = (t, prev[-1][1] if prev else "?", d)
    return out


def hexs(bs):
    return " ".join(hx(b) for b in bs)


def hx(b):
    """A byte as two hex digits, `??` for one the probe could not recover (a rejected capture is printed as it is, never a traceback)."""
    return f"{b:02x}" if b is not None else "??"


def cyc(n):
    return f"{n:>9d} ({n / TICK:8.1f} t)"


def describe(step, raw=False):
    """The step as a short list of facts. Times are CPU cycles from the step's first call, with model ticks (1/9000 s = 3763.2
    cycles) beside them. A run of more than 6 interrupts of one number is shown as its first 3, its last and its mean period."""
    t0 = step.t0
    head = (f"[{step.case}] {step.tag}: fn={step.fn:08x} args={','.join(f'{a:x}' for a in step.args)}"
            + (f" repeat={step.repeat} gap={step.gap}" if step.repeat > 1 else "") + (f" delay={step.delay}" if step.delay else ""))
    lines = [head]
    items = []
    for n, (ct, rv, cycles, rt) in enumerate(step.calls, 1):
        items.append((ct, 0, f"call {n}"))
        items.append((rt, 1, f"ret {n} = {rv:#x} ({cycles} cycles)"))
    if raw:
        for kind, t, p in step.events:
            if kind in ("pw", "pr"):
                off, idx, val, pc = p
                items.append((t, 2, f"{kind} 0x{0x1800 + off:04X} idx={idx} {'??' if val is None else f'{val:02x}'}  (pc {pc:08x})"))
    else:
        for t, cmd, params in commands(step):
            items.append((t, 2, f"command {cmd:02x}" + (f" params {hexs(params)}" if params else "")))
        ints = interrupts(step)
        by = {}
        for t, n, resp in ints:
            by.setdefault(n, []).append((t, resp))
        shown = set()
        for t, n, resp in ints:
            run = by[n]
            if len(run) > 6 and (t, resp) not in run[:3] + run[-1:]:
                continue
            items.append((t, 2, f"INT{n} response {hexs(resp)}"))
        for n, run in by.items():
            if len(run) > 6:
                period = (run[-1][0] - run[0][0]) / (len(run) - 1)
                items.append((run[-1][0], 2, f"INT{n}: {len(run)} in all, mean period {period:.0f} cycles ({period / TICK:.2f} t)"))
        for t, port, idx, val in volume_writes(step):
            items.append((t, 2, f"volume store 0x{port:04X} idx={idx} {hx(val)}"))
        seen_cb = {}
        for kind, t, p in step.events:
            if kind in ("cbsync", "cbready"):
                seen_cb[kind] = seen_cb.get(kind, 0) + 1
                if seen_cb[kind] <= 3 or kind == "cbsync":
                    items.append((t, 3, f"{kind} intr={p[0]} result {hexs(p[1])}"))
            elif kind == "take" and p["k"] <= 3:
                items.append((t, 3, f"take #{p['k']} words={p['words']} found={p['found']} touched={p['touched']}"))
        takes = [p for k, t, p in step.events if k == "take"]
        if len(takes) > 3:
            items.append((step.events[-1][1] if step.events[-1][1] else 0, 3, f"{len(takes)} takes, deltas {sorted({p['delta'] for p in takes if p['delta'] is not None})[:6]}.."))
    for kind, t, p in step.events:
        if kind == "take-hdr" and p["k"] <= 3:
            items.append((0, 4, f"take-hdr #{p['k']} {p['msf'][0]:02x}:{p['msf'][1]:02x}:{p['msf'][2]:02x} mode={p['mode']} sub={p['sub']}"))
    items.sort(key=lambda x: (x[0], x[1]))
    for t, _, text in items:
        if text.startswith("take-hdr"):
            lines.append(f"        {text}")
        else:
            lines.append(f"  [+{cyc(t - t0) if t0 is not None else t}] {text}")
    if step.st0:
        lines.append(f"  status-port reads: {step.st0}")
    for tag, (addr, data) in step.mem.items():
        lines.append(f"  mem {tag}: {data.hex(' ')}")
    return "\n".join(lines)


def brief(step, anchor=None, unit=TICK):
    """One line per step: the command, then every event as `name@ticks` (cycles with --cycles) from the command's write (INT, response bytes; a run of INT1 is
    its first, its count and its mean period), the callbacks, the return value of the call and its duration."""
    mark = "t" if unit == TICK else "c"
    t0 = step.t0
    cm = commands(step)
    base = cm[0][0] if cm else (anchor if anchor is not None else t0)
    if base is None:        # a rejected capture can have a step with no call logged
        base = 0
    parts = []
    if cm:
        parts.append("cmd " + " ".join(f"{c:02x}" + (f"[{hexs(p)}]" if p else "") for _, c, p in cm))
    ints = interrupts(step)
    by = {}
    for t, n, resp in ints:
        by.setdefault(n, []).append((t, resp))
    for t, n, resp in ints:
        run = by[n]
        if len(run) > 3 and (t, resp) not in run[:2]:
            continue
        parts.append(f"INT{n}@{(t - base) / unit:.1f}({hexs(resp)})")
    for n, run in by.items():
        if len(run) > 3:
            gaps = {}
            for (a, _), (b, _) in zip(run, run[1:]):
                g = round((b - a) / unit, 1)
                gaps[g] = gaps.get(g, 0) + 1
            parts.append(f"INT{n}x{len(run)} first@{(run[0][0] - base) / unit:.1f}{mark} gaps " + " ".join(f"{g}{mark}x{c}" for g, c in sorted(gaps.items())))
    cbs = callbacks(step)
    for t, kind, intr, res in cbs[:3]:
        parts.append(f"cb{kind}({intr})@{(t - base) / unit:.1f}[{hexs(res[:2])}]")
    if len(cbs) > 3:
        parts.append(f"cbs x{len(cbs)}")
    for n, (ct, rv, cycles, rt) in enumerate(step.calls, 1):
        parts.append(f"ret={rv:#x} in {cycles / unit:.1f}{mark}")
    for t, kind, p in callback_calls(step):
        parts.append(f"[in {kind} cb: {p['text']}@{(t - base) / unit:.1f}{mark}]")
    vols = volume_writes(step)
    if vols:
        parts.append("vol " + " ".join(f"{port & 0xF:x}.{idx}={hx(val)}" for _, port, idx, val in vols))
    takes = [p for k, t, p in step.events if k == "take"]
    if takes:
        parts.append(f"takes x{len(takes)} found {sorted({p['found'] for p in takes})[:4]}")
    hdrs = [p for k, t, p in step.events if k == "take-hdr"]
    if hdrs:
        parts.append("hdr " + " ".join(f"{p['msf'][0]:02x}:{p['msf'][1]:02x}:{p['msf'][2]:02x}/{p['sub'][0]},{p['sub'][1]},{p['sub'][2]:02x},{p['sub'][3]:02x}" for p in hdrs[:6]))
        if len(hdrs) > 6:
            parts.append(f"(+{len(hdrs) - 6} hdr)")
    for tag, (addr, data) in step.mem.items():
        if tag == "result" and data != bytes([FILL] * len(data)):
            parts.append(f"res {hexs(data)}")
    return f"{step.case}/{step.tag}: " + "  ".join(parts)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--exe", action="append", choices=sorted(EXES), help="which EXE's library (default: main; repeatable)")
    ap.add_argument("--cue", default=str(DEFAULT_CUE), help="the disc image in the drive (default build/us/MML.cue; read-only)")
    ap.add_argument("--out", default=str(DEFAULT_OUT), help="raw logs (default build/pc/libcd; must be under build/)")
    ap.add_argument("--only", action="append", metavar="CASE", help="only the steps of this case (and the init steps); cases: " + " ".join(CASES))
    ap.add_argument("--timeout", type=float, default=900.0)
    ap.add_argument("--redux", default=str(REDUX))
    ap.add_argument("--list", action="store_true", help="list the steps and exit")
    ap.add_argument("--full", action="store_true", help="the events of every step, one per line (default: one line per step)")
    ap.add_argument("--cycles", action="store_true", help="times in CPU cycles instead of model ticks (one line per step)")
    ap.add_argument("--raw", action="store_true", help="every port access of every step too")
    args = ap.parse_args(argv)
    try:
        steps = make_steps()
        if args.only:
            unknown = [c for c in args.only if c not in CASES]
            if unknown:
                raise SetupError("unknown case(s) " + " ".join(unknown) + "; cases: " + " ".join(CASES))
            steps = [s for s in steps if s["case"] in ALWAYS or s["case"] in args.only]
        prob = plan_problems(steps)
        if prob:
            raise SetupError("the selected steps need a callback no step installs first: " + "; ".join(prob[:3]))
        if args.list:
            for s in steps:
                print(f"{s['case']}: {s['tag']}")
            return 0
        redux = os.path.abspath(args.redux)
        cue = os.path.abspath(args.cue)
        if not Path(redux).is_file():
            raise SetupError(f"no Redux binary {args.redux} (make redux)")
        keys = args.exe or ["main"]
        # every path this run writes is judged here, before the first directory is created, file written or subprocess started
        pre = buildpath.Preflight(under_build, SetupError)
        out = pre.dir(args.out, "--out")
        for key in keys:
            pre.file(out / f"{key}.log", "the final log")
            pre.file(out / f"{key}.bios", "the BIOS record")
        parent = pre.scratch(SCRATCH_PARENT)
        try:
            out.mkdir(parents=True, exist_ok=True)
        except OSError as e:
            raise SetupError(f"--out {out}: {e.strerror or e}") from e
        rc = 0
        bioses, mixed = [], False
        for key in keys:
            try:
                parent.mkdir(parents=True, exist_ok=True)
                work = Path(tempfile.mkdtemp(prefix="mml-libcd-", dir=parent))
            except OSError as e:
                raise SetupError(f"scratch directory {SCRATCH_PARENT}: {e.strerror or e}") from e
            try:
                ok, msg, logs, bios = run_plan(redux, key, cue, steps, work, args.timeout)
                # the raw log is kept for a failed run too: it is the diagnostic
                write_output_file(out / f"{key}.log", (work / "probe.log").read_text() if (work / "probe.log").is_file() else "")
                # the probe log is parsed strictly (and re-judged by the sweeps), so the BIOS has a file of its own beside it
                write_output_file(out / f"{key}.bios", smoke.bios_record(bios), "the BIOS record")
            finally:
                shutil.rmtree(work, ignore_errors=True)
            if ok:
                msg = f"{msg} ({smoke.bios_text(bios)})"
            print(f"== {key}: {msg}")
            anchor = None
            for st in logs:
                print(describe(st, True) if args.raw else describe(st) if args.full else brief(st, anchor, 1 if args.cycles else TICK))
                if commands(st):
                    anchor = commands(st)[0][0]
            bioses.append(bios)
            _, why = smoke.common_bios(bioses)
            if why and not mixed:
                mixed = True      # the runs' own logs and BIOS records stay: they are the diagnostic
                print(f"redux_libcd: FAILED: {key}: {why} (a measurement that mixes BIOSes is not one measurement; see the .bios files in {out})", file=sys.stderr)
                rc = 1
            if not ok:
                print(f"redux_libcd: {key} FAILED: {msg} (raw log: {out / (key + '.log')})", file=sys.stderr)
                rc = 1
        return rc
    except SetupError as e:
        print(f"redux_libcd: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.SetupError as e:
        print(f"redux_libcd: setup error: {e}", file=sys.stderr)
        return 2
    except smoke.Terminated as e:
        print(f"redux_libcd: stopped by signal {e.signum}; Redux stopped and the scratch directory removed", file=sys.stderr)
        return 128 + e.signum


if __name__ == "__main__":
    sys.exit(main())
